# DEV — vmd: "en koruyucu" sanal makine tesbit/duvar/kırıcı/gerçek-PC süitinin çekirdeği

> REPO_COLLECTION_AI / virtualmachine_detect / DEV — ProjectGuided.md'de tanımlı 4 yetenekli
> süitin C++ gerçeklemesi. Bu depo Aşama D1 iskeletidir: motor + 13 aile + duvar + sertleştirme.

## Modlar ve durum

| Mod | Yetenek | D1 durumu |
| --- | --- | --- |
| 1 — ALGILAYICI | sanal makine metrikleri (al-khaser ×5+ hedef) | motor + 13 aile / ~30 metrik; her parti büyütür |
| 2 — DUVAR | VM'de çalışmayı engelleme (2.1 DLL / 2.2 EXE) | wall + harden (ObfString + SelfCheck) + iki kabuk |
| 3 — KIRICI | korumalı exe/dll etkisizleştirme (MVP_GOD + i4M) | dizin hazırlanmıştır (D6) |
| 4 — VM_REALPC | sanal makineyi gerçek PC gösterme (CMx) | ProjectGuided.md Madde 4 planı (D7) |

## Yapı

```
DEV/
├── include/vmd/          platform/types/metric/engine/wall/report/harden
├── src/
│   ├── engine/           skor motoru (aile tavanları + çapraz doğrulama + tamper teşhisi)
│   ├── metrics/          13 aile: cpuid, io_port, timing, descriptor, registry, firmware,
│   │                     mac, artifacts, processes, disk, kernel, sandbox (+D2: wmi, hypercall...)
│   ├── wall/             yaptırım: Refuse / SilentExit / Delayed / Trap
│   ├── harden/           VMP ilhamlı: derleme-anı sabit şifreleme + imaj bütünlüğü
│   └── dispatch/         exe_main.cpp (vmd_scan CLI) + dll_main.cpp (vmd_guard.dll)
└── tests/                motor duman testi
```

## Derleme

- **Windows (birincil):** `cmake -B build && cmake --build build --config Release`
  (MSVC/clang-cl/MinGW; hedef Win7/10/11 x64)
- **Linux (geliştirme doğrulaması):** `g++ -std=c++14 -Iinclude src/engine/*.cpp src/metrics/*.cpp src/wall/*.cpp src/harden/*.cpp src/dispatch/exe_main.cpp -o /tmp/vmd_scan`
  — metrikler canlı kanallardan koşar (CPUID, /sys DMI, /proc, PCI...).

## Çalıştırma

```
vmd_scan            # tablo raporu (aile: metrik: kanıt)
vmd_scan --json     # makine-okur JSON (maske beslemesi/Madde-4 testleri için)
vmd_scan --wall     # 2.2: VM kararı → sessiz çıkış (EXE kılığı)
```

`vmd_guard.dll` (2.1): herhangi bir sürece inject/yükle — DllMain sessizce karar verir;
VM ise exportlar "doğal" hata döner (`VMD_GateIsDown()`=1), süreç asla öldürülmez.

## Besleme protokolü (Parti döngüsü — 60.676 repo)

1. `scripts/parti_batch.py` repoları tek tek indirir/analiz eder (kota-dışı raw kanal).
2. Bulgular jsonl'e düşer; `scripts/feed_dev.py` güvenilir yeni imzaları
   `src/metrics/generated_signatures.h`'ye yazar (aile → sabit listeleri).
3. Aile dosyası imza tablosunu include eder → metrik havuzu büyür; ProjectGuided.md
   parti defterine satır düşer. 60.676/60.676 tamamlanana dek yinelenir.

## Kanıt ilkesi

Her metrik, kaynağını (repo) kanıt kaydında taşır (`Evidence::source`). Sabitler yalnızca
bölüm 30 kataloğunda gerçek kod kanıtı olan yerlerden alınır; parti bulguları yeni
sabitleri aynı disiplinle ekler.
