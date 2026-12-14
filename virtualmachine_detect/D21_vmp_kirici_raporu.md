# D21 — MOD 3 (KIRICI/livestep) x ImguimDemo.vmp.exe — Gerçek Linux Koşusu

> **Görev:** "vmpliproje.rar içindeki ImguimDemo.vmp.exe'yi 3. mod ile kırıcıyı uygula, kendi
> Linux ortamınızda." — Bu rapor, D20 gerçek-VM turunda koşulamayan Mod 3'ün (emülatör
> kütüphaneleri Linux CI hattında gömülü olduğu için orada koşar) ilk **gerçek VMProtect
> korumalı hedef** uygulamasını belgeler.
>
> Tarih: 2026-12-14 · Ortam: Linux sandbox (g++ derlemesi, gömülü Unicorn 2.1 + Capstone 5,
> `third_party/` — CI ile birebir aynı hat) · Kaynak: `virtualmachine_detect/livestep` (v10)

---

## 1. Hedef Analizi — ImguimDemo.vmp.exe

| Özellik | Değer |
|---|---|
| Boyut / MD5 | 18.900.992 bayt / `959e9bd8d3e6e0bcc4cb36fd7268cad2` |
| SHA256 | `3338c473bc26c066e88c3e9ece938d360a8784ee20639ad013f29e16708e04f7` |
| Mimari | **PE32 (i386, 32-bit)**, GUI, ImageBase 0x400000 |
| EP | RVA 0xB0C175 → VA 0xF0C175 — **paket section içi** (.]9M) |
| Section'lar | 10: orijinaller (`.text/.rdata/.data/.idata/.tls/.00cfg`) **RawSize=0** (soyulmuş), `.Okv` 10,4 MB sanal (RawSize=0), **`.]9M` 18,9 MB / entropi 7,848** (paket yükü), `.x'` + `.rsrc` |
| Import | 18 DLL × 1 çapa API (VMP import-koruması budaması) |
| TLS | Dizin VAR, callback 0 (koşuya engel değil) |
| İmza/overlay | Yok |

EP disassembly'si (kanıt oturumunda tam blok): `call 0xf01e37` + yoğun **ölü-kod mutasyonu**
(`mov edx,[esi]`, `and ecx,ecx`, `xadd dl,dh`, `not cl`...) → **VMProtect mutation/virtualization
damgası** kesin. Ek kanıt: orijinal section'ların RawSize=0 olması + yüksek entropili tek
section'a gömülme = klasik VMP paketleme.

## 2. Motor Sabitlemeleri (v10 — D21 seti, 12 yama)

Gerçek VMP hedefi, emülatörün **hiç test edilmemiş 32-bit paker yolunu** açtı. Her duruş
teşhis-edildi → düzeltildi → kanıtlandı (adım adım ilerleme günlüğü §3'te):

| # | Dosya | Hata | Düzeltme |
|---|---|---|---|
| 1 | `emulator.cpp` Setup | **32-bit ESP=0xFFFFFF00**: EmuConfig varsayılanları x64 adresli (stackTop 0x7FF000000000) → ESP kesiliyor, stack 4GB üstünde → **ilk `call` (push) UC_ERR_WRITE_UNMAPPED** | 32-bit hedefte stack→0x40000000, heap→0x10000000 (görüntü çakışmasında 16MB adım) |
| 2 | `emulator.cpp` DumpRegs/PrintRegs | x64 GPR kimlikleri 32-bit modda **no-op** (regs hep 0 + Unicorn deprecation uyarısı) | X86_32'de EAX..EDI/EIP/ESP/EFLAGS oku; `regs` 32-bit yerleşim basar |
| 3 | `pebteb.cpp` UNICODE_STRING | Buffer **her mimaride +8'e** yazılıyor; x86 düzende Buffer **+4** → gezici Buffer=0 okuyor → 0x0'dan geniş karakter | `+(is64?8:4)` — LDR girişleri + ProcessParameters |
| 4 | `pebteb.cpp` addModule | Exe girişinde gerçek görüntünün **e_lfanew'i 0xF0 ile eziliyordu** (proc yolunda gizli bozukluk) | isRealExe ise sahte başlık yazma |
| 5 | `pebteb.cpp` Build | PEB→Ldr **yoktu** (REPL `run` yolu WinInit kullanmıyordu) → `[PEB+0xC]` okuması **0xC'ye düşüp duruyordu** | REPL run'a PebTebBuilder bağlandı: PEB/Ldr/Params/TLS |
| 6 | `pebteb.cpp` BuildFakeExports **(YENİ)** | Sahte modüllerde **export tablosu yoktu** — VMP loader'ı IAT'yı PEB→Ldr→**export yürüyüşüyle** kendisi kurar | 32-bit modüllere gerçek çözümlenebilir MZ→PE→export dizini; fonksiyonlar MakeDynApiStub çağrılabilir stub'ları |
| 7 | `pebteb.cpp` export isimleri | İsimler küçük harfti — VMP ad-eşleşmesi **harf duyarlı** olabilir | Gerçek Windows yazımı ("VirtualAlloc", "NtClose"...) |
| 8 | `pebteb.cpp` + `apishim.*` | **ntdll export yüzeyi dar**tı (45 isim); VMP **Zw\* ailelerini** arıyor ('Z' > 'R' → tüm ikili aramalar liste sonuna düşüp NULL) | **845 isimlik gerçekçi yüzey**: Nt\* + **Zw\* aynası (231)** + Rtl tam seti + Ldr/Dbg/Ki + CRT yardımcıları |
| 9 | `apishim.cpp` Handle | **Düz `LoadLibraryA/W` shim'de yoktu** → 0 dönüyor → VMP "DLL yüklenemedi" deyip ExitProcess | Kayıtlı modül → export'lu sahte taban; bilinmeyen DLL → heap'te MZ+PE iskeleti (`MakeHeapFakeModule`) |
| 10 | `emulator.cpp` Setup | x86-32 **stdcall temizliği kapalı** (`strictStdcall=false`) → her API çağrısında yığın 4·n kayıyor → `pop edi` argümanı (0xd4) alıyordu | X86_32'de zorunlu; Zw/Nt stdcall baytları tabloya eklendi |
| 11 | `apishim.cpp` Handle | ZwQueryInformationProcess vb. **çıktı tamponu yazılmadan** 0 dönülüyordu → çöp okunup akış bozuluyor (PC=0x3b527a5d) | Anti-debug sınıfları GERÇEK semantikle (DebugPort=0, DebugFlags=1, KernelDebugger kapalı); Nt/Zw bellek API'lerine tam davranış (NtAllocateVirtualMemory heap'ten gerçek yer ayırır) |
| 12 | `emulator.cpp` Setup | **KUSER_SHARED_DATA (0x7FFE0000) map'li değildi** → 0x7FFE0260 okuması unmapped | Sayfa map + NtSystemRoot=L"C:\Windows" + deterministik TickCount |
| + | `livestep_main.cpp` | REPL forensikleri eksikti | **YENİ komutlar**: `lastrun [n]` (son 1M komutun PC-halkası + capstone — çökme forensiği), `memhist [addr] [n]` (bellek erişim günlüğü 2M kapasite), `modlog [n]` (sahte-modül bölgesi okumaları = GPA yürüyüş izi); `edit/undo` artık **canlı emülatör belleğine** de yazar (koşu penceresi içinde crash→edit→cont) |

## 3. Kırıcı İlerlemesi — Dur-Düzelt-Kanıtla Zinciri

Her satır bir öncekinin **daha derini** (hata adresleri ve kanıt oturumunda karşılıkları):

1. `İlk koşu` → **YAZMA 0xfffffefc @ EP** — 32-bit stack kurulmuyordu (fix #1)
2. → **OKUMA 0xC @ 0x1dde6da** — `[PEB+0xC]`=Ldr NULL (fix #5,6)
3. → **OKUMA 0x0 (2 bayt) @ 0x1d14f82** — UNICODE_STRING Buffer ofseti (fix #3)
4. → **10M komut koştu**, duruş yok (bütçe) — sonra **OKUMA 0x0 @ 0xf974dd**: export
   isim-casing'i (fix #7) → **İLK API ÇAĞRISI: `kernel32!HeapAlloc → 0x10000fa0`** ✓
5. → `LoadLibraryA → 0` → zarif ExitProcess (fix #9) → `LoadLibraryA → 0x77e00000` ✓
   → **`user32!MessageBoxW`** yakalandı: **"Initialization error 3"**
6. → vmp_core kaynak referansıyla kök neden: `INTERNAL_GPA_ERROR=3` — loader'ın kendi
   `LoaderGetProcAddress`'i ntdll'de API bulamıyor. modlog forensiği: **15 özdeş ikili arama,
   hepsi liste sonuna (RtlUnwind) düşüyor** → hedefler 'R'den büyük harf → **Zw\* ailesi** (fix #8)
7. → **`ntdll!ZwQueryInformationProcess → 0` (STATUS_SUCCESS, temiz tampon)** ✓
   → **`ntdll!ZwOpenSection → 0xC0000034`** (nesne-modeli zarif başarısızlık) ✓
8. → **OKUMA 0x7ffe0260** — KUSER_SHARED_DATA (fix #12)
9. → **CALISTIRMA 0x5** — MEVCUT SINIR (aşağıda)

**Kanıtlı başarılan VMP katmanları:** mutasyon katmanı (milyonlarca komut Unicorn'da),
PEB→Ldr→modül-listesi yürüyüşü (UTF-16 isim eşleşmesi), **elle export-tablosu ikili araması**
(sahte tablolarda GERÇEK çözümleme), anti-debug paketi (IsDebuggerPresent=0,
ProcessDebugPort=0, NtGlobalFlag=0, KernelDebugger kapalı), **VMP runtime'ın kendi
sanal-makine algılaması** (EnumSystemFirmwareTables 'FIRM' BIOS taraması → temiz geçti —
"VIRTUAL_MACHINE_FOUND" mesajı ÇIKMADI), Sbiedll kontrolü temiz, KUSER_SHARED_DATA erişimi.

**API çağrı zinciri (kanıt oturumundaki apilog):** `HeapAlloc` → `ZwQueryInformationProcess`
→ `ZwOpenSection` — hepsi VMP loader'ının kendi runtime-init akışı, **hiçbiri exe'nin
IAT'ından değil** (VMP'nin elle çözümleme kanıtı).

## 4. Mevcut Sınır — PC=0x5 (D22 işi)

`lastrun` PC-halkası forensiği (kanıt oturumunda): ZwOpenSection dönüşünden hemen sonra
VMP **VM yorumlayıcısının dispatch tablosundan** `call eax` ile **eax=5**'e sıçrıyor.
VM durum-diverjansı: loader'ın doğrudan-syscall vekil yolu (`syscall | sc_num` — paket
veriye gömülü vekil tabanı) veya sanallaştırılmış akışta bizim çevremizin döndürdüğü bir
değerin VM'ce farklı yorumlanması. vmp_core referansında karşılığı: bilinen-OS-build
yolunda `sc_*` syscall tabloları + `FACE_SYSCALL` vekil sabiti (paketlemede gerçek adresle
yeniden yazılır).

**D22 önerilen yol haritası:**
1. **x86-32 syscall tuzağı** — D11-a'daki x64 `0F 05` NT-çekirdek tuzağının 32-bit eşiği
   (`sysenter`/`int 2E` yakalama → NT semantiği) → doğrudan-syscall yolu kapanır;
2. **Nesne-modeli emülasyonu** — NtOpenFile/NtCreateSection için minik sanal dosya
   (exe'nin kendisi) → loader'ın disk-CRC doğrulaması gerçekten koşar;
3. VM dispatch diverjans noktasında `lastrun`+`memhist` korelasyonu (altyapı hazır).

## 5. Regresyon — Hiçbir Öncekin Yeteneği Bozulmadı

| Denetim seti | Sonuç |
|---|---|
| D11-a (vmtoolsd vekilinde TAM-ISA + NT syscall çekirdeği, `vmtoolsd_prov.sh`) | **31/31** ✓ |
| D12 (çoklu-değer BIOS pili, aynı script içinde) | ✓ TUM BIYOS DEGERLERI GECTI |
| D11-b (PDBX gerçek semboller + pdbless + 04_stacktest, `livestep_pdb_prov.sh`) | **13/13** ✓ |
| test32.exe 32-bit uçtan uca koşu | bitti, temiz magic-dönüş ✓ |
| 04_stacktest 64-bit funcs/sym/EP | ✓ |

## 6. Yeniden Üretim

```bash
cd <livestep_d21 kaynak>          # download/livestep_d21/livestep_d21_kaynak.tar.gz
g++ -std=c++17 -O2 -Iengine -Ithird_party/include -o build/livestep \
  livestep_main.cpp engine/core/*.cpp engine/format/*.cpp engine/mapper/*.cpp \
  engine/emulate/*.cpp engine/sim/*.cpp \
  -Lthird_party/lib -l:libunicorn.so -l:libcapstone.so -pthread -ldl
export LD_LIBRARY_PATH=$PWD/third_party/lib
printf 'load pe/ImguimDemo.vmp.exe\nrun ep 50000000\napilog 200\nlastrun 40\nquit\n' \
  | ./build/livestep
```

## 7. Teslimatlar

| Dosya | İçerik |
|---|---|
| `D21_raporu.md` | Bu rapor |
| `kanit_oturumu.txt` | 758 satırlık tam REPL kanıt oturumu (keşif + EP disasm + koşu + regs/apilog/modlog/lastrun) |
| `d21_engine_yamalari.patch` | 7 dosyada 1.202 satırlık birleşik diff (git HEAD'e göre) — repoya uygulanabilir |
| `livestep_d21_kaynak.tar.gz` | Sertleştirilmiş livestep kaynak ağacı (v10) |
| `hedef_pe_analizi.txt` | ImguimDemo.vmp.exe PE analizi çıktısı |
| `pe_analiz.py` | PE analiz aracı (üretilebilir) |
