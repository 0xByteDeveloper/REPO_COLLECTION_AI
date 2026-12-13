# livestep — Mod 3: "Açmadan process belleği gibi" konsol aracı

> Kaynak: MVP_GOD_SSS_TIER_SIMULATOR_UI motoru (engine/) — HTML/Web UI'sı TAMAMEN
> kaldırılmış, i4MConsoleLoader'ın REPL/edit-undo desenleriyle konsol kılığına
> çevrilmiş. Tasarım brifi: `../mod3_livestep_brief.md` (D4-MODE3-ANALYZE).

## Ne yapar

**LIVESTEP:** bir exe/dll'yi **dosyayı AÇMADAN** (çalıştırmadan) Windows-loader
akışıyla belleğe map eder — "bu dosya bir process olarak açılsaydı belleği nasıl
görünürdü" görünümü verir; belleği **görüp EDİTLER**, sonra **KOŞAR**
(Unicorn + API shim + stack/TEB/PEB). Koşu SONRASI bellek = packer'ın çözülmüş
depoladığı görüntü — yani sanal-korumalı binary'nin korumasını incelemek/kırmak
için gereken görünüm.

```
load <exe>      PE parse + Windows loader 7-adım map (reloc + shadow IAT)
info            EP/TLS/import/reloc özeti
sections/imports/strings
mem <addr>      hexdump (addr: 0x.. | ep | rva:..)
disasm <addr>   capstone çözümlemesi (Intel sözdizimi)
edit <addr> <hexbaytlar>   görüntüyü yamala — koşu öncesi patch
undo            son yamayı geri al
dump <file>     yamalanmış görüntüyü diske yaz
run [addr]      Unicorn emülasyonu (EP veya adr; IsDebuggerPresent=0,
                deterministik GetTickCount, ~200 API shim'i)
step [n] / regs / mem2 <addr>   koşu-SONRASI bellek (livestep'in özü)
funcs [n]       FAZ 3: pdbless fonksiyon tablosu (E8/E9 call-hedef taraması +
                export tablosu; refs = güven skoru, sıralı)
sym <addr>      FAZ 3: en yakın sembol çözümü ("sub_140001060+0x1a")
pdb <file.pdb>  D11-b: GERÇEK PDB sembolleri (PDBX taşıması: MSF 7.00 +
                S_GPROC32/S_PUB32) — sym/bt/apilog gerçek adlarla çözülür
vmtoolsd [fail] D11-a DERİN: kabuğun canlı-VM koşumu — vmtoolsd vekilinde,
                Unicorn TAM-ISA + NT syscall çekirdeği (0F 05 tuzağı) + sanal kovan
bt [n]          FAZ 3: koşu-sonrası yığın backtrace — dönüş adresleri
                sembollerle (frame-pointer'siz tarama)
apilog [n]      FAZ 3: shim API çağrı günlüğü — çağıran sembolleriyle
proc            Faz 3: tam K0-K10 process benzetimi (TLS→loader→threads)
```

## Derleme

- **g++ tek satır (Linux):**
  `g++ -std=c++17 -O2 -Iengine -Ithird_party/include -o livestep livestep_main.cpp engine/core/*.cpp engine/format/*.cpp engine/mapper/*.cpp engine/emulate/*.cpp engine/sim/*.cpp -Lthird_party/lib -l:libunicorn.so -l:libcapstone.so -pthread -ldl`
- **CMake:** `cmake -B build && cmake --build build`
- Windows: motor cross-platform; MSVC/MinGW derlenebilir (Unicorn/capstone
  Windows kütüphaneleri ayrıca gerekir).

## Kanıtlı senaryolar (bu derlemede)

- `pe/01_hello.exe`: map → mem → disasm → edit/undo → run → **koşu tamamlandı**
  (PC=0x1400010a6; WriteFile shim'i) → mem2 (koşu-sonrası IAT çözümlü görüntü).
- `pe/03_packer.exe` (packer senaryosu): run → tamam (VirtualAlloc shim'i
  çözülmüş kodu RWX bölgeye yazar — vmm.cpp izi).
- `pe/04_stacktest.exe` (FAZ 3 kanıtı — el yapımı iç içe çağrı PE'si):
  - `funcs` → 4 fonksiyon: entry (I) + sub_140001040/60/80 (C, refs-sıralı güven);
  - `run ep 8` (ortada dur) → `bt` → **#0 sub_140001040+0x5, #1 entry+0x9** —
    yığındaki GERÇEK dönüş adresleri sembollerle çözümlendi;
  - `apilog` → KERNEL32.DLL çağrıları `sub_140001080+0x6` çağıran-etiketiyle.
- Gerçek dünya ikilisi (ControlManagerCMD.exe, 88 import): `funcs` → **579
  fonksiyon** (call-hedef güven sıralı); `apilog` → CRT init API zinciri
  (setvbuf/_set_app_type...) çağıran sembolleriyle.
- **D12 (çoklu-değer BIOS pili): `vmtoolsd multi`** — tek RIP-hijack uyanışıyla
  BEŞ BIOS değeri yamalanır (SystemBiosVersion/BIOSVersion/SystemManufacturer/
  SystemProductName/VideoBiosVersion): tek NtOpenKey + 5×NtSetValueKey + NtClose
  = 7 syscall; kovan ölçümü: her değer 'VMware...'(KALDI) → Dell(GECTI) →
  **TUM BIYOS DEGERLERI GECTI**. GERÇEK BULGU (D12): çoklu kabukta js disp8
  menzili aşıldı (5 değer ≈ +289 > int8 127) → x86-64 uzun formu `js rel32`
  (0F 88) — derleyicilerin gerçek çözümü; mini-yorumlayıcıya da eklendi.
- **D11-a DERİN (canlı-VM koşumu — vmtoolsd vekilinde): `vmtoolsd`** — vekil
  PE (`pe/05_vmtoolsd.exe`) yüklenir; guestfix kayıt-yama kabuğu (372 bayt)
  .text sonu mağarasına enjekte edilir; KTRAP durumu kurulur (RIP=mağara,
  [rsp]=özgün çağıran — vmxgate RIP-hijack'ten uyanan thread); Unicorn
  **TAM x86-64 ISA**'sında koşar; `0F 05` syscall tuzağı gerçek Windows x64
  syscall ABI'siyle NT çekirdeği semantiği uygular (NtOpenKey→NtSetValueKey→
  NtClose + sanal kovan). Kanıt: 31/31 (`vmtoolsd_prov.sh`) — UTF-16 argümanlar
  + özgün dönüş + yığın paritesi + callee-saved korunumu + kovan ölçümü
  KALDI('VMware Virtual BIOS')→GECTI('Dell Inc.'). Hata yolu: `vmtoolsd fail`
  (NtOpenKey 0xC0000034 → js güvenlik dalı → temiz çıkış).

## Mimari (değişmedi — engine/ birebir MVP_GOD)

```
livestep_main.cpp   REPL (i4M deseni: menü + ParseAddr + edit-günlüğü)
engine/mapper/       PE map: DOS→base→sections→reloc(DIR64/HIGHLOW)→shadow IAT
engine/sim/          K0-K10: handle/thread/TEB/PEB + kooperatif zamanlayıcı
engine/emulate/      Unicorn sarmalayıcı + API shim (apishim.cpp ~200 girdi)
third_party/         libunicorn.so + libcapstone.so (+ include)
```

VMP-korumalı hedeflerde kullanım: `load → run` (koruma katmanı koşar) →
`mem2 <çözülmüş bölge>` → `dump` (dumpsuz unpacked görüntü) — Mod 3'ün görevi.
