// web.cpp — gömülü web paneli: 127.0.0.1:<port> — bulgu listesi + canlı skor
// (IWX ile aynı yaklaşım: bloksuz soket, tek iş parçacığı, /api JSON)
#include "iz.hpp"
#include <cstring>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#define SOCKET int
#define INVALID_SOCKET (-1)
#define closesocket(s) close(s)
#endif

namespace iz {
namespace web {
namespace {

std::string slurp_file(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return "";
    std::stringstream ss; ss << f.rdbuf();
    return ss.str();
}

std::string json_api(const std::shared_ptr<SystemSnapshot>& snap) {
    auto r = find::run(snap);
    auto root = std::make_shared<Json>();
    root->type = Json::Type::Obj;
    auto mk_n = [](double n) {
        auto j = std::make_shared<Json>(); j->type = Json::Type::Num; j->num = n; return j;
    };
    auto mk_s = [](const std::string& s) {
        auto j = std::make_shared<Json>(); j->type = Json::Type::Str; j->str = s; return j;
    };
    root->obj.emplace_back("skor", mk_n(r.score));
    root->obj.emplace_back("kan_emici", mk_n(r.kan_emici));
    root->obj.emplace_back("supheli", mk_n(r.supheli));
    root->obj.emplace_back("bilgi", mk_n(r.bilgi));
    root->obj.emplace_back("temiz", mk_n(r.temiz));
    root->obj.emplace_back("kaynak", mk_s(snap->label()));
    auto arr = std::make_shared<Json>(); arr->type = Json::Type::Arr;
    for (auto& f : r.findings) {
        auto j = std::make_shared<Json>(); j->type = Json::Type::Obj;
        j->obj.emplace_back("baslik", mk_s(f.title));
        j->obj.emplace_back("hukum", mk_s(verdict_str(f.verdict)));
        j->obj.emplace_back("onem", mk_n(f.severity));
        j->obj.emplace_back("detay", mk_s(f.detail));
        j->obj.emplace_back("neden", mk_s(f.why));
        j->obj.emplace_back("kapat", mk_s(f.fix));
        j->obj.emplace_back("modul", mk_s(f.module));
        arr->arr.push_back(j);
    }
    root->obj.emplace_back("bulgular", arr);
    return root->dump(1);
}

void send_all(SOCKET s, const std::string& data) {
    size_t off = 0;
    while (off < data.size()) {
        int n = static_cast<int>(send(s, data.data() + off,
                                      static_cast<int>(data.size() - off), 0));
        if (n <= 0) return;
        off += static_cast<size_t>(n);
    }
}

void serve_conn(SOCKET c, const std::shared_ptr<SystemSnapshot>& snap,
                const std::string& panel_html) {
    char buf[4096];
    int n = recv(c, buf, sizeof buf - 1, 0);
    if (n <= 0) return;
    buf[n] = 0;
    std::string req(buf);
    std::string path = "/";
    size_t sp = req.find(' ');
    if (sp != std::string::npos) {
        size_t sp2 = req.find(' ', sp + 1);
        if (sp2 != std::string::npos) path = req.substr(sp + 1, sp2 - sp - 1);
    }
    std::string body;
    const char* ctype = "text/html; charset=utf-8";
    if (util::starts_with(path, "/api")) {
        body = json_api(snap);
        ctype = "application/json; charset=utf-8";
    } else if (!panel_html.empty()) {
        body = panel_html;
    } else {
        body = "<h1>izleyiciFinder</h1><p>web/panel.html bulunamadı — /api kullanın</p>";
    }
    char hdr[256];
    std::snprintf(hdr, sizeof hdr,
                  "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\n"
                  "Connection: close\r\n\r\n", ctype, body.size());
    send_all(c, std::string(hdr) + body);
}

}  // namespace

int serve(int port, const std::shared_ptr<SystemSnapshot>& snap) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "WSAStartup hatası\n";
        return 1;
    }
#endif
    // port 0 = boş port ata (IWX geleneği)
    SOCKET srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv == INVALID_SOCKET) { std::cerr << "soket hatası\n"; return 1; }
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(static_cast<unsigned short>(port));
    if (bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof addr) != 0) {
        std::cerr << "bind hatası (port " << port << ")\n";
        closesocket(srv);
        return 1;
    }
    if (listen(srv, 8) != 0) { std::cerr << "listen hatası\n"; closesocket(srv); return 1; }
    // gerçek portu öğren
    sockaddr_in got{};
    socklen_t glen = sizeof got;
    getsockname(srv, reinterpret_cast<sockaddr*>(&got), &glen);
    int real_port = ntohs(got.sin_port);
    std::string panel = slurp_file(fs::path("web") / "panel.html");
    if (panel.empty()) panel = slurp_file("panel.html");
    std::cout << "izleyiciFinder web paneli: http://127.0.0.1:" << real_port << "/\n"
              << "(Ctrl+C ile durdur)\n" << std::flush;
    for (;;) {
        SOCKET c = accept(srv, nullptr, nullptr);
        if (c == INVALID_SOCKET) continue;
        serve_conn(c, snap, panel);
        closesocket(c);
    }
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}

}  // namespace web
}  // namespace iz
