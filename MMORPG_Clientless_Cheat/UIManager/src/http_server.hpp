// UIManager — Minimal HTTP sunucusu (localhost WebGUI için).
// Windows (WinSock2) ve POSIX (Linux/macOS) arasında taşınabilir.
// Basitlik için: istek başına bağlantı (Connection: close), sıralı işleme,
// 5 saniyelik recv timeout'u ile takılı bağlantılardan korunma.
#pragma once

#ifdef _WIN32
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <windows.h>
  typedef int socklen_t;
  #define UIM_CLOSESOCK closesocket
  #define UIM_INVALID_SOCKET INVALID_SOCKET
  typedef SOCKET uim_socket_t;
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <netinet/tcp.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  #include <cstring>
  #include <cerrno>
  typedef int uim_socket_t;
  #define UIM_CLOSESOCK close
  #define UIM_INVALID_SOCKET (-1)
#endif

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace uim {

struct HttpRequest {
    std::string method;
    std::string path;     // sorgu öncesi yol ("/api/cat")
    std::string query;    // ham sorgu ("i=3&p=2")
    std::map<std::string, std::string> params;  // URL-decode edilmiş
    std::map<std::string, std::string> headers; // küçük harf anahtarlar
    std::string body;

    bool has(const std::string& k) const { return params.count(k) > 0; }
    std::string get(const std::string& k, const std::string& def = "") const {
        auto it = params.find(k);
        return it == params.end() ? def : it->second;
    }
    int getInt(const std::string& k, int def) const {
        auto it = params.find(k);
        if (it == params.end() || it->second.empty()) return def;
        try { return std::stoi(it->second); } catch (...) { return def; }
    }
};

struct HttpResponse {
    int status = 200;
    std::string contentType = "text/html; charset=utf-8";
    std::string body;

    static HttpResponse json(std::string body) {
        HttpResponse r;
        r.contentType = "application/json; charset=utf-8";
        r.body = std::move(body);
        return r;
    }
    static HttpResponse html(std::string body) {
        HttpResponse r;
        r.contentType = "text/html; charset=utf-8";
        r.body = std::move(body);
        return r;
    }
    static HttpResponse notFound(std::string msg = "{\"error\":\"not found\"}") {
        HttpResponse r;
        r.status = 404;
        r.contentType = "application/json; charset=utf-8";
        r.body = std::move(msg);
        return r;
    }
};

namespace detail {

inline void setRecvTimeout(uim_socket_t s, int sec) {
#ifdef _WIN32
    DWORD ms = (DWORD)(sec * 1000);
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&ms, sizeof(ms));
#else
    struct timeval tv;
    tv.tv_sec = sec; tv.tv_usec = 0;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char*)&tv, sizeof(tv));
#endif
}

inline void disableNagle(uim_socket_t s) {
    int one = 1;
    setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const char*)&one, sizeof(one));
}

}  // namespace detail

class HttpServer {
public:
    using Handler = std::function<HttpResponse(const HttpRequest&)>;

    ~HttpServer() { closeListen(); }

    // Tercih edilen porttan başlayıp 'tries' kadar yukarı dener.
    // Başarılı olursa seçilen portu döner, olmazsa -1.
    int bindFirstFree(int preferredPort, int tries = 100) {
        for (int attempt = 0; attempt < tries; ++attempt) {
            int port = preferredPort + attempt;
            uim_socket_t s = socket(AF_INET, SOCK_STREAM, 0);
            if (s == UIM_INVALID_SOCKET) continue;
            int reuse = 1;
            setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char*)&reuse, sizeof(reuse));
            sockaddr_in addr;
            memset(&addr, 0, sizeof(addr));
            addr.sin_family = AF_INET;
            addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);  // sadece localhost
            addr.sin_port = htons((unsigned short)port);
            if (bind(s, (sockaddr*)&addr, sizeof(addr)) == 0) {
                if (listen(s, 32) == 0) {
                    listenSock_ = s;
                    return port;
                }
            }
            UIM_CLOSESOCK(s);
        }
        return -1;
    }

    // Engelleleyici kabul döngüsü. Handler exception fırlatırsa sunucu
    // çökmez, istemciye 500 döner.
    void serve(Handler handler) {
        if (listenSock_ == UIM_INVALID_SOCKET) return;
        running_ = true;
        while (running_) {
            sockaddr_in peer;
            socklen_t plen = sizeof(peer);
            uim_socket_t cs = accept(listenSock_, (sockaddr*)&peer, &plen);
            if (cs == UIM_INVALID_SOCKET) continue;
            handleConnection(cs, handler);
        }
    }

    void stop() { running_ = false; closeListen(); }

private:
    void closeListen() {
        if (listenSock_ != UIM_INVALID_SOCKET) {
            UIM_CLOSESOCK(listenSock_);
            listenSock_ = UIM_INVALID_SOCKET;
        }
    }

    void handleConnection(uim_socket_t cs, Handler& handler) {
        detail::setRecvTimeout(cs, 5);
        detail::disableNagle(cs);

        std::string raw;
        raw.reserve(8192);
        char buf[8192];
        size_t headerEnd = std::string::npos;

        // Başlıkları oku (maks 64 KB)
        while (raw.size() < 64 * 1024) {
            int n = (int)recv(cs, buf, sizeof(buf), 0);
            if (n <= 0) { UIM_CLOSESOCK(cs); return; }
            raw.append(buf, (size_t)n);
            headerEnd = raw.find("\r\n\r\n");
            if (headerEnd != std::string::npos) break;
        }
        if (headerEnd == std::string::npos) { UIM_CLOSESOCK(cs); return; }

        HttpRequest req;
        parseRequest(raw, headerEnd, req);

        // Gövdeyi oku (Content-Length kadar)
        size_t contentLen = 0;
        auto cl = req.headers.find("content-length");
        if (cl != req.headers.end()) contentLen = (size_t)strtoull(cl->second.c_str(), nullptr, 10);
        if (contentLen > 4 * 1024 * 1024) contentLen = 0;  // sınır
        std::string body = raw.substr(headerEnd + 4);
        while (body.size() < contentLen) {
            int n = (int)recv(cs, buf, sizeof(buf), 0);
            if (n <= 0) break;
            body.append(buf, (size_t)n);
        }
        req.body = body.substr(0, contentLen);

        HttpResponse resp;
        try {
            resp = handler(req);
        } catch (const std::exception& e) {
            resp.status = 500;
            resp.contentType = "application/json; charset=utf-8";
            resp.body = std::string("{\"error\":\"internal: ") + e.what() + "\"}";
        } catch (...) {
            resp.status = 500;
            resp.contentType = "application/json; charset=utf-8";
            resp.body = "{\"error\":\"internal\"}";
        }

        std::string statusText = resp.status == 200 ? "OK"
                               : resp.status == 404 ? "Not Found"
                               : resp.status == 400 ? "Bad Request" : "Error";
        char head[512];
        int hn = snprintf(head, sizeof(head),
                          "HTTP/1.1 %d %s\r\n"
                          "Content-Type: %s\r\n"
                          "Content-Length: %zu\r\n"
                          "Cache-Control: no-store\r\n"
                          "Connection: close\r\n\r\n",
                          resp.status, statusText.c_str(),
                          resp.contentType.c_str(), resp.body.size());
        // kismi yazma icin: gonderilen toplam bayt sayisini izleyerek donguyle gonder
        // (tek send() 2MB+ govdede yarida kesilebilir; Windows'ta ozellikle)
        {
            const char* p = head;
            size_t left = (size_t)hn;
            while (left > 0) {
                int n = send(cs, p, (int)(left > 65536 ? 65536 : left), 0);
                if (n <= 0) break;
                p += n; left -= (size_t)n;
            }
        }
        {
            const char* p = resp.body.data();
            size_t left = resp.body.size();
            while (left > 0) {
                int n = send(cs, p, (int)(left > 65536 ? 65536 : left), 0);
                if (n <= 0) break;
                p += n; left -= (size_t)n;
            }
        }
        UIM_CLOSESOCK(cs);
    }

    static void parseRequest(const std::string& raw, size_t headerEnd, HttpRequest& req) {
        size_t lineEnd = raw.find("\r\n");
        std::string reqLine = raw.substr(0, lineEnd);
        size_t sp1 = reqLine.find(' ');
        size_t sp2 = reqLine.rfind(' ');
        if (sp1 == std::string::npos || sp2 == sp1) return;
        req.method = reqLine.substr(0, sp1);
        std::string target = reqLine.substr(sp1 + 1, sp2 - sp1 - 1);
        size_t q = target.find('?');
        if (q == std::string::npos) {
            req.path = target;
        } else {
            req.path = target.substr(0, q);
            req.query = target.substr(q + 1);
        }
        parseQuery(req.query, req.params);

        size_t pos = headerEnd != std::string::npos ? lineEnd + 2 : raw.size();
        while (pos < headerEnd) {
            size_t eol = raw.find("\r\n", pos);
            if (eol == std::string::npos || eol > headerEnd) eol = headerEnd;
            std::string line = raw.substr(pos, eol - pos);
            pos = eol + 2;
            size_t colon = line.find(':');
            if (colon == std::string::npos) continue;
            std::string key = line.substr(0, colon);
            std::string val = line.substr(colon + 1);
            for (auto& c : key) if (c >= 'A' && c <= 'Z') c = (char)(c + 32);
            size_t vs = val.find_first_not_of(" \t");
            if (vs != std::string::npos) val = val.substr(vs);
            req.headers[key] = val;
        }
    }

    static void parseQuery(const std::string& q, std::map<std::string, std::string>& out) {
        size_t pos = 0;
        while (pos < q.size()) {
            size_t amp = q.find('&', pos);
            if (amp == std::string::npos) amp = q.size();
            std::string pair = q.substr(pos, amp - pos);
            pos = amp + 1;
            if (pair.empty()) continue;
            size_t eq = pair.find('=');
            std::string k = eq == std::string::npos ? pair : pair.substr(0, eq);
            std::string v = eq == std::string::npos ? "" : pair.substr(eq + 1);
            out[urlDecode(k)] = urlDecode(v);
        }
    }

    static std::string urlDecode(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (size_t i = 0; i < s.size(); ++i) {
            if (s[i] == '%' && i + 2 < s.size()) {
                int hi = hexVal(s[i + 1]), lo = hexVal(s[i + 2]);
                if (hi >= 0 && lo >= 0) {
                    out += (char)((hi << 4) | lo);
                    i += 2;
                    continue;
                }
            }
            if (s[i] == '+') out += ' ';
            else out += s[i];
        }
        return out;
    }

    static int hexVal(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }

    uim_socket_t listenSock_ = UIM_INVALID_SOCKET;
    volatile bool running_ = false;
};

}  // namespace uim
