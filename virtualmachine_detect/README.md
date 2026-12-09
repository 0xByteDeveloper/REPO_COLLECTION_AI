# download/ — Teslim Dosyaları (REPO_COLLECTION_AI · virtualmachine_detect)

> Bu klasördeki dosyalar kullanıcıya teslim edilen nihai çıktılardır. Oluşturma: 2026-12-09.

## Kılavuz ve envanter (önceki turlar)

| Dosya | İçerik |
| --- | --- |
| `ProjectGuided.md` | DEV projesinin birincil kılavuzu: 4 madde analizi + referans araç çıkarımları + D1..D8 oturum planı + **Parti Defteri** (ilerleme kaydı) |
| `virtualmachine_detect.md` | v4 kuratörlük: 1.661 girdi + bölüm 29 matrisi (62 repo × 17 aile) + bölüm 30 teknik kataloğu |
| `firstscan.md` | 60.666 kayıtlık tam envanter |
| `favorite.md` | en iyi 500 seçki |
| `guided.md` | yol haritası + Vn+3 raporu + **D1 oturum raporu (bölüm 18–20)** |

## Parti döngüsü raporları

| Dosya | İçerik |
| --- | --- |
| `parti1_report.md` | Parti 1 final raporu: 1.972 repo analiz, aile dağılımı, 13 elle kazınmış yeni teknik, vgk 13 vektör, besleme döngüsü kanıtı |

## DEV C++ projesi (D1 iskeleti — çalışır durumda)

`DEV/` — "en koruyucu" süit çekirdeği:

- `README.md` + `CMakeLists.txt` (Windows MSVC/MinGW birincil; Linux geliştirme kanalı)
- 48 çalışan metrik / 14 aile (13 elle + `generated_signatures.h` veri-eşlikli 6'sı) — al-khaser'in
  kataloğunun ~1,2 katı; hedef 200+ (5×), her parti büyütür
- Motor: ağırlıklı skor + aile tavanları + çapraz doğrulama + tamper teşhisi (`engine/`)
- DUVAR (Mod 2): `wall/` (Refuse/SilentExit/Delayed/Trap) + `harden/` (VMD_OBF + SelfCheck)
- Kabuklar (2.1/2.2): `dispatch/exe_main.cpp` (vmd_scan CLI) + `dispatch/dll_main.cpp` (vmd_guard.dll)
- KIRICI (Mod 3) için hazırlanmış yer: `src/breaker/README.md` (D6)
- `tests/test_engine.cpp` — duman testi 8/8; g++ 14.2 ile derlenip Linux'ta canlı koşar

Derleme (geliştirme kutusu):
```
cd DEV && g++ -std=c++17 -Iinclude -Isrc/metrics -o vmd_scan \
  src/engine/*.cpp src/metrics/*.cpp src/wall/*.cpp src/harden/*.cpp src/dispatch/exe_main.cpp
./vmd_scan            # rapor; --json makine çıktısı; --wall 2.2 davranışı
```
