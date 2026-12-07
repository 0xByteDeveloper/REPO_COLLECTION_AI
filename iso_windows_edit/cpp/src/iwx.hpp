// iwx.hpp — iso_windows_edit (IWX) C++ motoru ortak başlığı
// Windows ISO kontrolcüsü: denetle → kilitle → üret → izle → doğrula
// v0.2.0 — tek ikili, gömülü veri tabanı, gömülü web arayüzü (127.0.0.1:boş port)
#pragma once

#include <algorithm>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace iwx {

// ---------------------------------------------------------------------------
// Versiyon
// ---------------------------------------------------------------------------
inline const char* VERSION = "0.2.0";

// ---------------------------------------------------------------------------
// Minik JSON değeri + çözümleyici (raporların ve gömülü verinin okunması için)
// ---------------------------------------------------------------------------
struct Json;
using JsonPtr = std::shared_ptr<Json>;

struct Json {
    enum class Type { Null, Bool, Num, Str, Arr, Obj } type = Type::Null;
    bool b = false;
    double num = 0;
    std::string str;
    std::vector<JsonPtr> arr;
    std::vector<std::pair<std::string, JsonPtr>> obj;  // sıra korunur

    bool is_null() const { return type == Type::Null; }
    bool is_str() const { return type == Type::Str; }
    bool is_num() const { return type == Type::Num; }
    bool is_arr() const { return type == Type::Arr; }
    bool is_obj() const { return type == Type::Obj; }

    const Json* get(const std::string& key) const {
        for (auto& [k, v] : obj) if (k == key) return v.get();
        return nullptr;
    }
    std::string get_str(const std::string& key, const std::string& def = "") const {
        const Json* j = get(key); return (j && j->is_str()) ? j->str : def;
    }
    double get_num(const std::string& key, double def = 0) const {
        const Json* j = get(key); return (j && j->is_num()) ? j->num : def;
    }
    long get_long(const std::string& key, long def = 0) const {
        return static_cast<long>(get_num(key, static_cast<double>(def)));
    }
    std::vector<std::string> get_str_list(const std::string& key) const {
        std::vector<std::string> out;
        const Json* j = get(key);
        if (j && j->is_arr())
            for (auto& e : j->arr) if (e->is_str()) out.push_back(e->str);
        return out;
    }
    static std::string escape(const std::string& s) {
        std::string o;
        for (char c : s) {
            switch (c) {
                case '"': o += "\\\""; break;
                case '\\': o += "\\\\"; break;
                case '\n': o += "\\n"; break;
                case '\r': o += "\\r"; break;
                case '\t': o += "\\t"; break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        char buf[8]; std::snprintf(buf, sizeof buf, "\\u%04x", c);
                        o += buf;
                    } else o += c;
            }
        }
        return o;
    }
    std::string dump(int indent = 0) const {
        std::string pad(indent * 2, ' '), pad2((indent + 1) * 2, ' ');
        switch (type) {
            case Type::Null: return "null";
            case Type::Bool: return b ? "true" : "false";
            case Type::Num: {
                char buf[32]; std::snprintf(buf, sizeof buf, "%g", num);
                return buf;
            }
            case Type::Str: return "\"" + escape(str) + "\"";
            case Type::Arr: {
                std::string o = "[";
                for (size_t i = 0; i < arr.size(); ++i) {
                    if (i) o += ",";
                    if (indent) o += "\n" + pad2;
                    o += arr[i]->dump(indent + 1);
                }
                if (indent && !arr.empty()) o += "\n" + pad;
                return o + "]";
            }
            case Type::Obj: {
                std::string o = "{";
                for (size_t i = 0; i < obj.size(); ++i) {
                    if (i) o += ",";
                    if (indent) o += "\n" + pad2;
                    o += "\"" + escape(obj[i].first) + "\": " + obj[i].second->dump(indent + 1);
                }
                if (indent && !obj.empty()) o += "\n" + pad;
                return o + "}";
            }
        }
        return "null";
    }
};

// Recursive-descent JSON çözümleyici (özgün)
JsonPtr json_parse(const std::string& text);
inline JsonPtr json_load(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return nullptr;
    std::stringstream ss; ss << f.rdbuf();
    return json_parse(ss.str());
}

// ---------------------------------------------------------------------------
// Yardımcılar
// ---------------------------------------------------------------------------
namespace util {

inline bool starts_with(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && 0 == s.compare(0, p.size(), p);
}
inline bool ends_with(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && 0 == s.compare(s.size() - p.size(), p.size(), p);
}
inline bool contains(const std::string& s, const std::string& p) {
    return s.find(p) != std::string::npos;
}
inline std::string to_lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return s;
}
inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}
inline std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == d) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}
inline std::string join(const std::vector<std::string>& v, const std::string& d) {
    std::string o;
    for (size_t i = 0; i < v.size(); ++i) { if (i) o += d; o += v[i]; }
    return o;
}
inline std::string replace_all(std::string s, const std::string& from, const std::string& to) {
    size_t pos = 0;
    while ((pos = s.find(from, pos)) != std::string::npos) {
        s.replace(pos, from.size(), to);
        pos += to.size();
    }
    return s;
}
inline bool read_file(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    std::stringstream ss; ss << f.rdbuf(); out = ss.str();
    return true;
}
inline bool write_file(const fs::path& p, const std::string& content) {
    std::error_code ec;
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);
    std::ofstream f(p, std::ios::binary);
    if (!f) return false;
    f << content;
    return true;
}
// Komut çalıştır, stdout'u döndür (Windows: _popen, POSIX: popen)
std::string run_capture(const std::string& cmd, int* exit_code = nullptr);
bool have_tool(const std::string& name);

}  // namespace util

// ---------------------------------------------------------------------------
// Gömülü veri tabanı (data_gen.cpp — build_data*.py üretir)
// ---------------------------------------------------------------------------
namespace data {

struct Service {
    std::string name, display, role, tier, risk, source;
    bool permanent = false;
};
struct Task {
    std::string path, purpose, tier, source;
};
struct Policy {
    std::string hive, path, name, type, purpose, source, tier;
    long value = 0;
};
struct AppxEntry {
    std::string name, display, tier;
};
struct PerfEntry {
    std::string name, kind, action, effect, ram, tier, risk, source;
};
struct SvchostMap {
    std::string service, group, what, fix, source;
    std::vector<std::string> endpoints;
};

struct Database {
    JsonPtr services_j, tasks_j, registry_j, appx_j, fingerprints_j, svchost_j,
            drivers_j, watchdog_j, vanilla_j, perf_j;
    std::vector<JsonPtr> domains_spy_j, domains_extra_j, domains_update_j,
            domains_thirdparty_j;

    std::vector<Service> services;
    std::vector<Task> tasks;
    std::vector<Policy> policies;
    std::vector<AppxEntry> appx;
    std::vector<PerfEntry> perf;
    std::vector<SvchostMap> svchost;
    std::vector<std::string> spy, extra, update, thirdparty_domains,
            thirdparty_labels;

    bool load();  // gömülü dizgeleri çözümle
    size_t total_entries() const;
};

Database& db();  // tekil örnek

// Profiller: tier kümeleri (Python tarafıyla aynı)
const std::vector<std::string>& profile_tiers(const std::string& profile);
extern const std::vector<std::string> PROFILES;  // profil isimleri

}  // namespace data

// ---------------------------------------------------------------------------
// Sistem görünümü soyutlaması (denetim motorunun gözleri)
// ---------------------------------------------------------------------------
struct ServiceState { std::string name; long start = -1; bool running = false; };
struct NetConn {
    long pid = 0; std::string process; std::string remote; std::string proto;
    std::string state;
};

class SystemView {
public:
    virtual ~SystemView() = default;
    virtual std::string label() const = 0;
    virtual std::vector<ServiceState> services() const = 0;
    virtual bool task_exists(const std::string& path) const = 0;
    virtual std::optional<long> reg_dword(const std::string& hive,
                                          const std::string& path,
                                          const std::string& name) const = 0;
    virtual std::vector<std::string> hosts_entries() const = 0;
    virtual std::vector<std::string> appx_installed() const = 0;
    virtual std::string product_string() const { return ""; }
    virtual std::vector<NetConn> net_connections() const { return {}; }
    virtual std::map<long, std::vector<std::string>> svchost_pids() const {
        return {};  // pid -> svchost içindeki servisler
    }
    virtual std::vector<std::pair<std::string, long>> autologgers() const {
        return {};  // oturum adı -> Start değeri
    }
    virtual std::vector<std::string> filter_drivers() const { return {}; }
    virtual std::vector<std::string> files_present() const { return {}; }  // imaj köküne göre
};

// Mock: demo ve testler için (editli/vanilla simülasyonu)
class MockSystemView : public SystemView {
public:
    MockSystemView(bool edited, const std::string& distro, const std::string& lbl);
    std::string label() const override { return label_; }
    std::vector<ServiceState> services() const override;
    bool task_exists(const std::string& path) const override;
    std::optional<long> reg_dword(const std::string& hive, const std::string& path,
                                  const std::string& name) const override;
    std::vector<std::string> hosts_entries() const override;
    std::vector<std::string> appx_installed() const override;
    std::string product_string() const override { return product_; }
    std::vector<NetConn> net_connections() const override;
    std::map<long, std::vector<std::string>> svchost_pids() const override;
    std::vector<std::pair<std::string, long>> autologgers() const override;
    std::vector<std::string> filter_drivers() const override;
    std::vector<std::string> files_present() const override;

    bool edited = false;
    std::string distro, label_, product_;
};

// JSON döküm görünümü: IWX-LiveAudit.ps1 / isowx collectors çıktısı
class JsonDumpView : public SystemView {
public:
    explicit JsonDumpView(const fs::path& json_path);
    std::string label() const override { return label_; }
    std::vector<ServiceState> services() const override;
    bool task_exists(const std::string& path) const override;
    std::optional<long> reg_dword(const std::string& hive, const std::string& path,
                                  const std::string& name) const override;
    std::vector<std::string> hosts_entries() const override;
    std::vector<std::string> appx_installed() const override;
    std::string product_string() const override;
    std::vector<NetConn> net_connections() const override;

    JsonPtr root;
    std::string label_;
    std::map<std::string, ServiceState> svc_;
    std::set<std::string> tasks_;
    std::map<std::string, long> regs_;  // "HKLM\path\name" -> değer
    std::vector<std::string> hosts_, appx_;
    std::vector<NetConn> conns_;
    std::string product_;
};

// Canlı görünüm: komut çıktılarını çözümleyen görünüm (Windows'ta netstat/tasklist)
class LiveView : public SystemView {
public:
    explicit LiveView(std::string lbl);
    std::string label() const override { return label_; }
    std::vector<ServiceState> services() const override;
    bool task_exists(const std::string& path) const override;
    std::optional<long> reg_dword(const std::string& hive, const std::string& path,
                                  const std::string& name) const override;
    std::vector<std::string> hosts_entries() const override;
    std::vector<std::string> appx_installed() const override;
    std::string product_string() const override;
    std::vector<NetConn> net_connections() const override;
    std::map<long, std::vector<std::string>> svchost_pids() const override;
    std::string label_;
};

}  // namespace iwx
