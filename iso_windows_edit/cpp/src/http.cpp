// http.cpp — gömülü mini HTTP sunucusu (bağımlılıksız, C++17)
// 127.0.0.1 üzerinde BOŞ PORTA bağlanır (bind :0 → işletim sistemi atar),
// konsola http://127.0.0.1:<port>/ adresini yazar (kullanıcı isteği x2).
#include "modules.hpp"

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
using sock_t = SOCKET;
#define IWX_INVALID_SOCKET INVALID_SOCKET
#define iwx_close(s) closesocket(s)
#else
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#define sock_t int
#define IWX_INVALID_SOCKET (-1)
#define iwx_close(s) ::close(s)
#endif

namespace iwx {
namespace http {

static void handle_client(sock_t c, const Server::Handler& handler);
static Request parse_request(const std::string& raw);

Server::Server(Handler handler) : handler_(std::move(handler)) {}

int Server::listen_loop(uint16_t preferred_port) {
#ifdef _WIN32
        WSADATA wsa;
        if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
            std::cerr << "[http] WSAStartup hatası\n";
            return -1;
        }
#endif
        sock_t srv = ::socket(AF_INET, SOCK_STREAM, 0);
        if (srv == IWX_INVALID_SOCKET) { perror("socket"); return -1; }
        int yes = 1;
        ::setsockopt(srv, SOL_SOCKET, SO_REUSEADDR,
                     reinterpret_cast<const char*>(&yes), sizeof yes);

        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // sadece 127.0.0.1
        addr.sin_port = htons(preferred_port);          // 0 = boş port seç
        if (::bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof addr) < 0) {
            perror("bind"); iwx_close(srv); return -1;
        }
        if (::listen(srv, 16) < 0) { perror("listen"); iwx_close(srv); return -1; }

        // seçilen portu öğren
        sockaddr_in actual{};
        socklen_t len = sizeof actual;
        ::getsockname(srv, reinterpret_cast<sockaddr*>(&actual), &len);
        uint16_t port = ntohs(actual.sin_port);

        std::cout << "\n=================================================\n"
                  << " IWX Web Arayüzü hazır\n"
                  << " Tarayıcıda aç: http://127.0.0.1:" << port << "/\n"
                  << " (sadece bu makineden erişilir — 127.0.0.1)\n"
                  << " Durdurmak için: Ctrl+C\n"
                  << "=================================================\n"
                  << std::flush;

        while (true) {
            sockaddr_in cli{};
            socklen_t clen = sizeof cli;
            sock_t c = ::accept(srv, reinterpret_cast<sockaddr*>(&cli), &clen);
            if (c == IWX_INVALID_SOCKET) continue;
            handle_client(c, handler_);
            iwx_close(c);
        }
        return 0;  // erişilmez (sonsuz döngü)
}

static void handle_client(sock_t c, const Server::Handler& handler) {
    // istek başlıklarını oku (basit: boş satıra kadar)
    std::string raw;
    char buf[2048];
    while (raw.find("\r\n\r\n") == std::string::npos && raw.size() < 8192) {
        int n = static_cast<int>(::recv(c, buf, sizeof buf, 0));
        if (n <= 0) break;
        raw.append(buf, static_cast<size_t>(n));
    }
    Request req = parse_request(raw);
    Response resp = handler(req);
    std::ostringstream o;
    const char* status_text = resp.status == 200 ? "OK"
                            : resp.status == 404 ? "Not Found"
                            : "Error";
    o << "HTTP/1.1 " << resp.status << " " << status_text << "\r\n"
      << "Content-Type: " << resp.content_type << "\r\n"
      << "Content-Length: " << resp.body.size() << "\r\n"
      << "Cache-Control: no-store\r\n"
      << "Connection: close\r\n\r\n"
      << resp.body;
    std::string out = o.str();
    ::send(c, out.data(), static_cast<int>(out.size()), 0);
}

static Request parse_request(const std::string& raw) {
        Request req;
        size_t line_end = raw.find("\r\n");
        std::string first = line_end == std::string::npos ? raw : raw.substr(0, line_end);
        auto parts = util::split(first, ' ');
        if (parts.size() >= 2) {
            req.method = parts[0];
            std::string target = parts[1];
            size_t q = target.find('?');
            if (q == std::string::npos) req.path = target;
            else {
                req.path = target.substr(0, q);
                req.query = target.substr(q + 1);
            }
        }
        return req;
}

}  // namespace http
}  // namespace iwx
