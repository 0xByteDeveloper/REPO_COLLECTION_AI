// vmd — wall2.h
// DUVAR v2 (Madde 2, "erişilemez duvar"): VMProtect 3.x runtime kazımasından
// (xiangu/universalObfusPublicSrc, görev D3-WALL-ANALYZE) taşınan katmanlı zırh.
//
// Katmanlar (kaynak: runtime/core.cc, runtime/loader.cc, core/intel.cc):
//   A) Integrity Core  — CRC bölge tablosu + tablonun self-CRC'si + rastgele bölge
//      örneklemesi (intel.cc:9366-9428 AddCheckCRCSection + 21444-21513 desen) +
//      açılışta ÜÇLÜ tarama (disk dosya + bellek + tablo) (loader.cc:1910-2176).
//   B) Anti-Debug Core— PEB doğrudan okuma (core.cc:759), NtQIP DebugPort/
//      DebugObjectHandle (core.cc:785-801), CloseHandle(0xDEADC0DE) hilesi
//      (loader.cc:2427), 0xCC giriş taraması (loader.cc:2113), Linux TracerPid
//      harf-harf parse (core.cc:407), SIGTRAP yutma testi.
//   C) Zehir (delayed death) — ihlalde mesaj YOK: geç ölümlü doğal başarısızlık
//      (intel.cc:9366 dönüş-adresi zehirlenmesi deseni — process-içi eşdeğer).
//   D) Tembel yeniden karar — kapı çağrılarında rastgele tek aile-metrik rehberi:
//      karar zamana yayılır, tek yama noktası yoktur.
// Karar dışarı sızmaz; gürültü yok. Temiz konakta yaptırım yok.
#pragma once

#include "types.h"
#include "wall.h"   // WallMode (yaptırım kipleri — DUVAR v2 mevcut kipleri kullanır)

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace vmd {

// Zırh katmanı durumları. Dışarıya açılmaz (yalnız iç gözlem; rapor VERMEZ).
enum class ArmorStatus : int {
    Ok = 0,
    Tampered = 1,   // Integrity Core ihlali — kod/veri yamalanmış
    Debugged = 2,   // Anti-Debug Core ihlali — hata ayıklayıcı/tuzak
    Poisoned = 3    // zehir devrede: geç ölümlü doğal başarısızlık sayacı çalışıyor
};

class WallV2 {
public:
    static WallV2& get();

    // ---- kurulum -----------------------------------------------------------
    // arm(): Integrity Core kurar (bölge tablosu + self-CRC + rastgele pencere
    // boyutları). Bir kez; mükerrer çağrı no-op. Tam tarama açılışta yapılır.
    void arm();
    bool armed() const { return armed_.load(); }

    // ---- sorgu katmanları ---------------------------------------------------
    // sample_integrity(): bir RASTGELE bölgeyi doğrular (amortize tembel kontrol,
    // VMP cmRdtsc+rand desen). Yanlış = Tampered.
    ArmorStatus sample_integrity();

    // probe_debugger(): Anti-Debug Core'un tamamını bir kez koşar.
    ArmorStatus probe_debugger();

    // ---- kapı (2.1 DLL kılığı) --------------------------------------------
    // gate(): export başı çağrısı. Karar motor kararıyla VEYA zırh katmanlarının
    // gerçek-zamanlı oylarıyla konur; zehir devreye girerse "doğal" hata kodu.
    // Dönüş: true = çalış (temiz); false = reddet/başarısız ol.
    bool gate(Verdict engine_verdict);

    // ---- yaptırım (2.2 EXE kılığı) ----------------------------------------
    // enforce(): zırh katmanlarını koşar, motor kararıyla birleştirir ve varsa
    // DUVAR modunu uygular. Temiz ortamda hiçbir şey yapmaz.
    void enforce(Verdict engine_verdict, WallMode mode);

    // Zehir sayacı (yalnız iç gözlem/diagnostik; üretimde raporlanmaz).
    ArmorStatus status() const { return status_; }
    int poison_calls_left() const { return poison_left_.load(); }

private:
    WallV2() = default;

    struct CrcRegion {
        const uint8_t* addr;
        std::size_t len;
        uint64_t stored;   // negatif-salt'lı saklanan hash (VMP: hash = 0 - hash)
    };

    void build_region_table();
    bool full_integrity_ok();
    void poison_now();                 // sessiz: sayaç kur, hiçbir mesaj yok
    bool debugger_present() const;     // B katmanının saf sorgusu

    std::vector<CrcRegion> regions_;
    uint64_t table_self_ = 0;          // tablonun kendi hash'i
    std::atomic<bool> armed_{false};
    std::atomic<int> poison_left_{0};  // >0: zehir sayacı (geç ölüm)
    ArmorStatus status_ = ArmorStatus::Ok;
    std::atomic<uint64_t> probe_count_{0};
};

} // namespace vmd
