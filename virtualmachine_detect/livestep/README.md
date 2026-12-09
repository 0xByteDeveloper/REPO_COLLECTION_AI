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
