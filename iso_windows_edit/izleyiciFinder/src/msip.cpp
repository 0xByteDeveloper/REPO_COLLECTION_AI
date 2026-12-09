// msip.cpp — x11 MS-IP AKILLI: Microsoft'in resmî (haftalık değişen) IP aralıkları
//
// SENİN GÖZLEMIN: "svchost benden izinsiz Microsoft'a bağlanıyor, IP'ler sürekli değişiyor"
// ARAŞTIRMA SONUCU (kaynaklar → docs/ARASTIRMA_svchost_ms_baglantilari.md):
//   1) Microsoft IP aralıklarını resmî olarak HAFTALIK değiştirir: "Azure IP Ranges
//      and Service Tags" JSON'u (microsoft.com/en-us/download/details.aspx?id=56519)
//      her hafta yenilenir; yeni aralıklar kullanıma girmeden ≥1 hafta önce listelenir.
//   2) KANIT: eski sabit listemizdeki 13.107.x (vortex) ve 20.190.x/20.191.x (WNS)
//      blokları 2026-12-07 resmî dosyasında YOK — o yüzden sabit IP listesi bayatlar,
//      asıl çözüm ALAN ADI (hosts 0.0.0.0) + servise özel güvenlik duvarı kuralıdır.
//   3) WNS (bildirim) sayfası IP'leri bilinçli yayınlamaz: "IP address ranges will
//      change periodically" — FQDN'leri sabittir (*.notify.windows.com, 443).
//   4) HAYATİ KORUMA: svchost.exe'nin TAMAMINI kapatırsan internet gider — çünkü
//      DNS İstemcisi (Dnscache), DHCP (Dhcp), Ağ Konumu (NlaSvc) AYNI svchost
//      süreçleri içinde çalışır (forum kanıtları: Comodo/Wilders). Bu motor,
//      hayati servis taşıyan svchost'u ASLA kesmez (AKILLI KORUMA).
//
// Katmanlar:
//   A) gömülü DB: ms_ip_ranges.araliklar (316 resmî CIDR — 184 WU/DO + uç aileleri)
//   B) taze dosya: state/ms_ip_ranges.json (`msip guncelle` — haftalık resmî JSON)
//   C) hayati servis listesi: ms_ip_ranges.hayati_servisler (7 servis)
#include "iz.hpp"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>

#ifdef _WIN32
#include <windows.h>
#endif

namespace iz {
namespace msip {

namespace {

struct Range {
    uint32_t net = 0;
    int bits = 32;
    std::string etiket;
    std::string aile;
};

std::mutex g_mtx;
std::vector<Range> g_gomulu;      // gömülü DB aralıkları (bir kez çözümlenir)
std::vector<Range> g_dosya;        // taze state/ms_ip_ranges.json aralıkları
std::string g_dosya_tarih;
bool g_gomulu_yuklendi = false;
std::vector<std::pair<std::string, std::string>> g_hayati;   // (servis, neden)
std::atomic<bool> g_dosya_denendi{false};

// state/ms_ip_ranges.json — `msip guncelle` üretir; yoksa gömülü kullanılır
fs::path dosya_yolu() {
    return fs::path("state") / "ms_ip_ranges.json";
}

void cozmle_gomulu() {   // DB'den CIDR'leri bir kez çözümle
    std::lock_guard<std::mutex> lk(g_mtx);
    if (g_gomulu_yuklendi) return;
    g_gomulu_yuklendi = true;
    auto& db = data::db();
    if (!db.msip) return;
    if (const Json* arr = db.msip->get("araliklar")) {
        for (auto& e : arr->arr) {
            if (!e || !e->is_obj()) continue;
            Range r;
            if (!parse_cidr(e->get_str("cidr"), r.net, r.bits)) continue;
            r.etiket = e->get_str("etiket");
            r.aile = e->get_str("aile");
            g_gomulu.push_back(std::move(r));
        }
    }
    if (const Json* h = db.msip->get("hayati_servisler"))
        for (auto& e : h->arr)
            if (e && e->is_obj())
                g_hayati.emplace_back(e->get_str("servis"), e->get_str("neden"));
}

void dosya_yukle() {   // taze dosya varsa (msip guncelle) yükle
    bool beklenen = g_dosya_denendi.exchange(true);
    (void)beklenen;
    std::lock_guard<std::mutex> lk(g_mtx);
    if (!g_dosya.empty()) return;   // zaten yüklü
    JsonPtr j = json_load(dosya_yolu());
    if (!j || !j->is_obj()) return;
    const Json* arr = j->get("araliklar");
    if (!arr || !arr->is_arr()) return;
    std::vector<Range> taze;
    for (auto& e : arr->arr) {
        if (!e || !e->is_obj()) continue;
        Range r;
        if (!parse_cidr(e->get_str("cidr"), r.net, r.bits)) continue;
        r.etiket = e->get_str("etiket");
        r.aile = e->get_str("aile");
        taze.push_back(std::move(r));
    }
    if (!taze.empty()) {
        g_dosya = std::move(taze);
        g_dosya_tarih = j->get_str("tarih", j->get_str("changeNumber", "taze"));
    }
}

bool kapsar(const Range& r, uint32_t ip) {
    if (r.bits < 0 || r.bits > 32) return false;
    uint32_t mask = r.bits == 0 ? 0u : (r.bits == 32 ? 0xFFFFFFFFu : (0xFFFFFFFFu << (32 - r.bits)));
    return (ip & mask) == (r.net & mask);
}

}  // namespace

bool ipv4_to_u32(const std::string& ip, uint32_t& out) {
    unsigned a, b, c, d;
    // yalnızca "d.d.d.d" biçimi — nokta sayısını elle doğrula (scanf %u ateleyebilir)
    int n = std::sscanf(ip.c_str(), "%u.%u.%u.%u", &a, &b, &c, &d);
    if (n != 4) return false;
    if (a > 255 || b > 255 || c > 255 || d > 255) return false;
    out = (a << 24) | (b << 16) | (c << 8) | d;
    return true;
}

bool parse_cidr(const std::string& cidr, uint32_t& net, int& bits) {
    size_t s = cidr.find('/');
    if (s == std::string::npos) {
        if (!ipv4_to_u32(cidr, net)) return false;
        bits = 32;
        return true;
    }
    if (!ipv4_to_u32(cidr.substr(0, s), net)) return false;
    int b = atoi(cidr.c_str() + s + 1);
    if (b < 0 || b > 32) return false;
    bits = b;
    return true;
}

std::string classify(const std::string& ip) {
    uint32_t u;
    if (!ipv4_to_u32(ip, u)) return "";
    cozmle_gomulu();          // DB aralıklarını garanti yükle (dene/guncelle komutları için)
    dosya_yukle();
    std::lock_guard<std::mutex> lk(g_mtx);
    // 1) taze dosya (haftalık güncel — en doğru)
    for (auto& r : g_dosya)
        if (kapsar(r, u))
            return r.etiket + " [resmî ServiceTags · taze " + g_dosya_tarih +
                   " — IP'ler haftalık değişir, alan adı bloğu asıl çözüm]";
    // 2) gömülü anlık görüntü (DB: 2026-12-07 · changeNumber 430)
    for (auto& r : g_gomulu)
        if (kapsar(r, u))
            return r.etiket + " [resmî ServiceTags · gömülü anlık görüntü — "
                   "`izleyiciFinder msip guncelle` ile tazele · IP'ler haftalık değişir]";
    return "";
}

std::pair<int,int> aralik_sayilari() {
    cozmle_gomulu();
    dosya_yukle();
    std::lock_guard<std::mutex> lk(g_mtx);
    return {(int)g_gomulu.size(), (int)g_dosya.size()};
}

std::string dosya_tarihi() {
    dosya_yukle();
    std::lock_guard<std::mutex> lk(g_mtx);
    return g_dosya_tarih;
}

std::string hayati_servis(const std::string& svchost_services) {
    cozmle_gomulu();
    if (svchost_services.empty()) return "";
    std::string s = util::lower(svchost_services);
    std::lock_guard<std::mutex> lk(g_mtx);
    for (auto& [ad, neden] : g_hayati)
        if (util::contains(s, util::lower(ad))) return ad;
    return "";
}

// ---------------------------------------------------------------------------
// msip guncelle — Windows: resmî haftalık JSON'u indir → state/ms_ip_ranges.json
// (Sayfa: microsoft.com/en-us/download/details.aspx?id=56519 — onay sayfasından
//  ServiceTags_Public_YYYYMMDD.json bağlantısı çekilir; etiketler:
//  AzureCloud + AzureUpdateDelivery + ActionGroup)
// ---------------------------------------------------------------------------
int guncelle(std::string& mesaj) {
#ifdef _WIN32
    fs::create_directories(fs::path("state"));
    // PowerShell tek seferde: sayfayı çek → JSON URL'ini bul → indir → filtrele → yaz
    const char* ps =
        "$ErrorActionPreference='Stop';"
        "$conf=(Invoke-WebRequest 'https://www.microsoft.com/en-us/download/confirmation.aspx?id=56519' -UseBasicParsing).Content;"
        "$m=[regex]::Match($conf,'https://download\\.microsoft\\.com[^\"''<> ]+ServiceTags_Public_\\d+\\.json');"
        "if(-not $m.Success){throw 'ServiceTags baglantisi bulunamadi'};"
        "$tmp=Join-Path $env:TEMP 'iz_st.json';"
        "Invoke-WebRequest $m.Value -OutFile $tmp;"
        "$j=Get-Content $tmp -Raw|ConvertFrom-Json;"
        "$out=@();"
        "foreach($t in @('AzureUpdateDelivery','ActionGroup','AzureCloud')){"
        "  $v=$j.values|Where-Object{$_.name -eq $t};"
        "  if($v){foreach($p in $v.properties.addressPrefixes){"
        "    $et=switch($t){'AzureUpdateDelivery'{'MS - Windows Update teslim agi (Delivery Optimization)'}"
        "                    'ActionGroup'{'MS - Azure Monitor/uyari kanali'}"
        "                    default{'MS/Azure bulut araligi (resmi ServiceTags) - 3. parti da barindirabilir'}};"
        "    $out+=@{cidr=$p;etiket=$et;aile=($t -replace '\\..*','');guven=$(if($t -eq 'AzureCloud'){'orta'}else{'yuksek'})}}}};"
        "$kaynak=$m.Value; $ix=$kaynak.LastIndexOf('_');"
        "$tarih=$kaynak.Substring($ix+1,$kaynak.Length-$ix-6);"
        "@{tarih=$tarih;changeNumber=$j.changeNumber;kaynak=$kaynak;araliklar=$out}|"
        "ConvertTo-Json -Depth 4 -Compress|Set-Content -Encoding UTF8 'state/ms_ip_ranges.json';"
        "Write-Output ('OK: '+$out.Count+' aralik · tarih '+$tarih+' · changeNumber '+$j.changeNumber)";
    std::string cmd = std::string("powershell -NoProfile -ExecutionPolicy Bypass -Command \"") +
                      ps + "\"";
    FILE* f = _popen(cmd.c_str(), "r");
    if (!f) { mesaj = "_popen hatası"; return 1; }
    std::string out;
    char buf[512];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    int rc = _pclose(f);
    mesaj = out;
    if (rc != 0) return 2;
    // önbelleği tazele
    {
        std::lock_guard<std::mutex> lk(g_mtx);
        g_dosya.clear();
    }
    g_dosya_denendi = false;
    aralik_sayilari();
    return 0;
#else
    mesaj = "msip guncelle yalnızca Windows'ta indirir (resmî sayfa + PowerShell).\n"
            "Linux'ta elle: ServiceTags_Public_*.json indir → state/ms_ip_ranges.json\n"
            "biçimi: {\"tarih\":\"YYYYMMDD\",\"araliklar\":[{\"cidr\":\"13.104.128.0/23\",\"etiket\":\"MS — …\",\"aile\":\"vortex\"}]}";
    return -1;
#endif
}

std::string durum_ozeti() {
    auto [gomulu, dosya] = aralik_sayilari();
    std::string s = "gömülü resmî IPv4 aralığı: " + std::to_string(gomulu) +
                    " (2026-12-07 · changeNumber 430 · +40 IPv6 kaydı ayrıca DB'de — "
                    "canlı izleme IPv4 odaklı: netstat ayrımcısı)";
    if (dosya > 0)
        s += " · taze dosya: " + std::to_string(dosya) + " (" + dosya_tarihi() + ")";
    else
        s += " · taze dosya yok (msip guncelle ile haftalık indir)";
    cozmle_gomulu();
    std::lock_guard<std::mutex> lk(g_mtx);
    s += " · hayati svchost koruması: " + std::to_string(g_hayati.size()) + " servis";
    return s;
}

}  // namespace msip
}  // namespace iz
