# GOD MOD SSS TIER — FAZ 2: 70.864-REPO TAM SWEEP

> Süreklilik belgesi. Bu faz, DEEP listesindeki **70.864 reponun tamamının**
> part-part indirilip **her satırının** taranmasını ve tüm packer/algoritma
> bilgelerinin AVENGERS_PLUS_HARDCORE motoruna entegrasyonunu kapsar.

## Hedef (kullanıcı talimatı)

- 70.866 repoyu part-part indir ("3000 veya 5000 ne uyuyorsa"), her partı analiz et,
  her satır / her algoritma / her kod / her kelime / her işlevi öğren, AVENGERS'e ekle.
- Sonraki partı indir — kesintisiz (askeri düzen, 10 job / oturum bütçesi).
- Sonuç: "GOD MOD SSS TIER" PACKER TESPİT EDİCİ + UNPACKER (C++, DEV_PLUS).

## Altyapı (scripts/godmod2/)

| Bileşen | İşlev |
|---|---|
| `manifest.json` | 70.864 repo × 24 DEEP kategorisi; her repo için `status` (pending/done/empty/fail_dl/fail_tar) — kesintisizlik durumu |
| `build_manifest.py` | Öncelik sıralı part üretimi (P01-P17) |
| `godmod_pipeline.py` | Dalga akışı: paralel indir (24× curl, 32MB limit) → extract → PRUNE (yalnız kaynak/metin) → tara → JSONL → temizle |
| `godmod_scanner.py` | **Satır-satır** sinyal tarayıcı: magic (\xNN escape + uzun hex + boşluklu YARA/DIE hex), 90+ kripto/format sabiti, packer adları + sürüm çiftleri, algoritma uygulama kanıtları, dosya adı sinyalleri |
| `runner.sh` | P01→P17 sıralı kesintisiz koşucu (pending kalmadıysa partı atlar) |
| `watcher.sh` | Part bittiğinde otomatik: aggregate → generate_sweep → derleme |
| `aggregate.py` | Part JSONL → frekans/sürüm-merdiveni/yeni-magic raporu (specs/PXX_report.*) |
| `generate_sweep.py` | Raporlardan C++ tablo üretimi (`src/up_gm_sweep.inc`): kSweepHex + kSweepVer + kSweepDie + kSweepPG |
| `special_scan.py` | İmza-DB özel taraması (DIE .sgdb, PEiD userdb, YARA) — 15.000+ ham imza |

## Motor entegrasyonu (DEV_PLUS/src/)

- `up_gm_sweep.cpp` — 4 katmanlı sweep taraması:
  1. **kSweepHex**: 70K taramadan frekans-doğrulanmış yeni magic'ler (≥4 repo, ≥2 non-fork)
  2. **kSweepDie**: DIE/PEiD imza-DB'lerinden aile-normalize hex imzalar (933+)
  3. **kSweepPG**: PackGenome (CCS'23) unpacking-stub imzaları — **K-of-N eşleşme**
     (N>10 → ⌊N×0.7⌋; N≤10 → tümü) + overlay-öncesi konum filtresi
  4. **kSweepVer**: packer-sürüm string merdivenleri (case-insensitive ASCII + UTF-16LE)
- **FP disiplini**: her aday imza 12 temiz sistem binary'sinde denenir; eşleşen elenir.
  Motor testi: /bin/ls, python3, bash, git, curl, make → 0 FP.
- `up_gm_detect.cpp` — **VMProtect 3.5.1 sızıntı katmanı** (MulanYueh/VMProtect3.5.1):
  - EP bölgesinde `B8 DE C0 AD DE` (loader hata yolu, intel.cc:23977) — güven 95
  - FACE0000 dword taraması (runtime/common.h:74-204) — ≥2 vuruş → VMP 3.x
  - 3.5.x RASTGELE bölüm adı şeması (core.cc:3561 — ".Xxx0")
  - 3100-bayt sahte export (pefile.cc:1257, CheckDebugger) — güven 96
  - SDK marker'ları `EB 10 "VMProtect begin"` / `EB 0E "VMProtect end"`
  - PACKER_INFO gizli tespit (bölüm adı rastgele olsa bile)
- `tests/godmod_tests.sh` **[H]** bölümü: sweep FP + die-db + tablo bütünlüğü testleri.
- Gerçek örnek doğrulama: `vmp351_runtime.dll` (VMP 3.5.1 .NET runtime) → FACE tespiti ateşleniyor.

## Part ilerlemesi

| Part | Kapsam | Repo | Durum | Satır |
|---|---|---|---|---|
| P01 | VMP+THM+ENG+A3X+DET | 3.636 | ✅ 3.400 done (63 fail: silinmiş repo) | 111.157.766 |
| P02 | CFX+EAZ+NTR+SMA | 2.857 | koşuyor | — |
| P03/P04 | D4 (de4dot/.NET) A/B | 10.632 | sırada | — |
| P05 | UPX+KPE+EMU | 4.619 | sırada | — |
| P06/P07 | DRX A/B + ASR | 5.740 | sırada | — |
| P08 | PYC+JS | 4.712 | sırada | — |
| P09/P10 | JVM+KUR+WXA / WXA+IOT+DEV | 9.903 | sırada | — |
| P11-P17 | OYN + SRB | 25.229+1.768 | sırada | — |

Derin denetim (subagent) bulguları: `specs/deep_4a_tespit_repolari.md` (PackGenome
811 imza + API parmak izleri + FFRI rakip-zayıflık haritası) ve
`specs/deep_4b_vmprotect_351.md` (VMP 3.5.1 tam çözümleme — EP stub, FACE,
PACKER_INFO, VM yapısı, anti-debug envanteri).

## Nasıl devam edilir (sonraki oturum)

1. `cd /home/z/my-project/scripts/godmod2 && nohup bash runner.sh &` — manifest'teki
   pending repolardan kaldığı yer devam eder.
2. `nohup bash watcher.sh &` — biten partları otomatik entegre eder.
3. Tüm partlar bitince: `python3 aggregate.py P01 P02 ... && python3 generate_sweep.py`
   + `make` + `tests/godmod_tests.sh` + zip + push.
