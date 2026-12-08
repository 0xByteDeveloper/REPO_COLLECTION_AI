# THANOS_PLUS_HARDCORE_FULL_CPP DEV_PLUS v1.0 — AVENGERS GOD MOD SSS TIER

> **DEV'in (v5.0 bulucu) üzerine yazılmış UNPACK motoru.** Bulucu değişmedi;
> açıcı, planlayıcı ve envanter eklendi. Hedef: "unpack edebilirse eder" —
> statik yolu olan her şey **bayt-özdeş** açılır; olmayanlar için satır-kanıtlı
> kademeli plan + araç envanteri.

## Mimari

```
┌────────────────────────────  DEV (v5.0 — değişmedi)  ─────────────────────┐
│ Bulucu: T İmza · H Heuristik · A Entropi · N Metadata · S Kurallar        │
│         T+ ImportHash · H+ DosX · Ω (DEEP 24 kategori hasat katmanı)      │
│         9.423 imza + 76 kural + 1.395 hasat imzası · 59/59 öz-denetim    │
└──────────────────────────────────┬───────────────────────────────────────┘
                                   ▼
┌────────────────────────  DEV_PLUS (bu sürüm)  ───────────────────────────┐
│ up_algo    : NRV2B/D/E (UCL 1.03 birebir) · LZMA1 (LZMA SDK semantiği)   │
│              DEFLATE (RFC1951) · adler32 · UPX filtre kaldırıcıları       │
│ up_upx     : PE32(i386)/PE32+(amd64) + ELF32/64 — "upx -d" bayt-özdeşi   │
│              (PackHeader · b_info zinciri · IAT/exports/relocs · filtre)  │
│ up_formats : PyInstaller (5.x LE + 6.x BE cookie) · asar · wxapkg        │
│ up_engine  : planlayıcı (kademeli graf) + envanter + orkestratör          │
│ knowledge/ : unpack_graphs.inc + tool_inventory.inc                      │
│              (DEEP süpürme hasadından ÜRETİLDİ — satır kanıtlı)           │
└──────────────────────────────────────────────────────────────────────────┘
```

## Ne GERÇEKTEN açılır (bayt-özdeş oracle kanıtı)

| Hedef | Yöntem | Oracle |
|---|---|---|
| UPX PE32 (i386) | NRV2B/D/E·LE32/8/LE16, LZMA; 0x24/0x26/0x49 filtreleri; import+reloc rekonstrüksiyonu | `upx -d` çıktısına **bayt-özdeş** (5 yöntem × PE32/PE32+) |
| UPX PE32+ (amd64) | aynı çekirdek, LEXX=LE64 | bayt-özdeş |
| UPX ELF32/64 | kuyruk-PackHeader taraması · l_info/p_info/b_info zinciri · PT_LOAD + boşluklar | `upx -d` çıktısına bayt-özdeş (`ls`, `grep`, `bash` 1.3MB dahil) |
| PyInstaller | MEI cookie (klasik LE-24 **ve** 6.x BE-88 `!8sIIII64s`) · TOC (BE `!IIIIBc`) | gerçek PyInstaller 6.22 derlemesi üzerinde 11/11 giriş |
| asar (Electron) | BE başlık + JSON indeks | elle üretilmiş arşiv üzerinde |
| wxapkg | 0xBE + BE indeks (0xED son) | elle üretilmiş arşiv üzerinde |
| LZMA1 (yardımcı) | SDK birebir (init rep {1,1,1,1}, Align CONST/LAST) | `xz` çıktısına bayt-özdeş (200KB rastgele dahil) |

Bilinen sınır: PE kaynak (rsrc) tabloları ve DLL export'larında `upx -d`'nin
kendisiyle ~16 baytlık fark kalabilir (upx -d orijinalle de aynı farkı üretir);
EXE akışı (yukarıdaki tablo) tam eşleşir.

## Statik yolu OLMAYAN aileler → plan + envanter

Örnek — VMProtect için `thanos_up plan dosya.exe`:
1. Ortam hazırlığı (anti-analiz bypass) — kanıt: gerçek repo satırı
2. OEP'e ulaşım — kanıt: `3H54N/vmprotect-dumper:vmprotect_dumper_universal.c:639`
3. Bellek dökümü — kanıt: `alsgh5016/Unpacker:src/unpacker/unpackers/_qiling_shared.py:139`
4. IAT onarımı (Scylla/ImpRec) — kanıt: hasat satırı
5. Bölüm/başlık onarımı
6. Devirtualizasyon (NoVmp/VTIL — 3.0-3.5)

`thanos_up envanter VMProtect` → KozDbg, KozVM, Scylla, ScyllaHide, NoVmp,
NoVmpy, Unipacker, x64dbg… her kayıt DEEP teyitli provenance ile.
**Kullanıcının tarif ettiği senaryo**: "vmp x.x.x'te LZMA'yı önce yaparsan
IAT'yi çözemezsin" — planın UYARI alanında, hasattan çıkan satır kanıtlarıyla.

## Testler

- v5.0 devralma: **41/41** temel paket + **59/59** SSS öz-denetim + **0/60** FP
- DEV_PLUS paketi (`tests/devplus_tests.sh`): **12/12**
  (up_algo 7/7 · PE/ELF oracle 7 · biçimler 3 · FP 0)
- Oracle yöntemi: hedef **her zaman** `upx -d` / `xz -d` / gerçek derleme
  çıktısıdır; "kendi kendine doğru" test yok.

## Kaynaklar (portlar)

| Modül | Kaynak | Lisans |
|---|---|---|
| NRV2B/D/E | UCL 1.03 `src/{n2b,n2d,n2e}_d.c`, `getbit.h` | GPLv2+ (M.F.X.J. Oberhumer) |
| LZMA1 | LZMA SDK `LzmaDec.c` semantiği (pylzma src/sdk) | kamu malı |
| UPX biçimi | UPX `src/pefile.cpp` (unpack0/rebuildImports/rebuildRelocs), `src/p_lx_elf.cpp`, `src/p_unix.cpp` (unpackExtent/find_overlay_offset) | GPLv2+ (upx/upx) |
| DEFLATE | v4.0 `tools/pipe/ziparc.hpp` (RFC1951) | proje içi |
| PyInstaller | PyInstaller `archive/readers.py` (CArchive 6.x BE cookie) | GPLv2+ |
