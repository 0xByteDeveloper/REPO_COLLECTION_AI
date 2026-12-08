# THANOS_PLUS_HARDCORE_FULL_CPP — AVENGERS_PLUS_HARDCORE (DEV_PLUS v2.0)

- 95 depo yeniden indirildi (92 içerikli + 1 boş + 2 silinmiş) ve UNPACK motoru
  dahil satır-satır yeniden denetlendi → eksik algoritmaların TAMAMI portlandı
- **Yeni UNPACK yolları**: `up_crypt` (şifreli-PE KPA deşifresi — bayt-özdeş
  gidiş-dönüş testli) · `up_carve` (gömülü nesne çıkarma + PNG/ZIP/JPEG boyut
  çözücüleri) — `thanos_up decrypt` / `thanos_up carve` / unpack'a otomatik
- **Yeni bulucu modülleri**: aph_forensics (19 koruyucu-forensik algoritması +
  514 kötücül aile tablosu) · aph_authenticode (DER/CMS imzalayan) ·
  aph_floss (statik kod çözücü puanlama + Go stack-string)
- **16 hata düzeltmesi**: fat Mach-O hiç tanınmıyordu · elfRelro asla
  atanmıyordu (her ELF'e haksız +8) · Rich/import tutarlılığı eksikti ·
  UTF-16 tek-hiza dizgiler kayboluyordu · MS-DOS EP hesaplanmıyordu (909 imza
  ölüydü) · Spinel step>window reload yolu · differingBytes uzunluk farkı ·
  PyPackerDetect EP-bölümü kuralları 3 yerde sapmıştı · RWX şiddeti ·
  11 DosX anomalisi eksikti · risk modeli artıkları · IOC kategorileri · ...
- Spinel diff TAM port (hash-onaylı taşınma tespiti + aralık entropileri +
  eşleştirmeli diffSections) · `--gen-yara` (binscope IOC-skorlu sentez)
- Testler: run_tests 35+ · devplus 4/4 · **aph_tests 34/34** · selftest 59/59 · 0 FP
- İkililer: thanos / thanos_up (Linux) + .exe (Windows x86-64 statik) — C++17 sıfır bağımlılık
- Belgeler: docs/AVENGERS_PLUS_HARDCORE.md (tam listeler) · HARDCORE_95_MATRIX.md güncellendi
