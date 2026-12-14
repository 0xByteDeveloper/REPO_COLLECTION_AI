# D20 — Gerçek-VM canlı test raporu (ZBX köprüsü, VMware Windows 10)

> Tarih: 2026-12-14 · Hedef: **VMware Virtual Platform**, Windows 10 1909
> (10.0.18363.418), host DESKTOP-DL9HKLV, kullanıcı Admib.
> Yol: ZBX v4 köprüsü (MQTT broker.emqx.io + AES-256-GCM, `sh`/`fs.*`/`shot`).
> Binary kaynağı: vmd-windows-build CI artefaktı `vmd-win64-msvc` (commit
> cad7616, MSVC x64). Aktarım: base64 parça + `copy /b` + `certutil -decode`
> + `Expand-Archive` (535 KB zip, 23 sn). Hedef klasör:
> `C:\Users\Admib\Desktop\VMDetection` (bin/ + logs/).

## Sonuç panosu

| Test | Sonuç | Kanıt |
| --- | --- | --- |
| Mod 1 — vmd_scan (tam) | **skor=1.000 VIRTUAL_MACHINE** | 261 metrik, 11 aile kanıtı, ~1.9 sn |
| Mod 1 — --json | geçerli JSON | yerelde çözümlendi: 261 metrik / skor 1 / 11 aile |
| Mod 1 — --god (GOD MOD) | AKTİF | FP matrisi 13 aile "FP riski DÜŞÜK"; integrity+antidebug TEMİZ; SelfCheck DOĞRULANDI |
| Mod 1 — vmd_test (50 kontrol) | **50/50, 0 hata** | "sonuç: 0 hata \| skor=1.000 karar=VIRTUAL_MACHINE aile_kanıtı=11" |
| Mod 2.2 — wall2 EXE kılığı | sessiz yaptırım | rapor basıldı + exit 0 (VM kararı → sessiz çıkış) |
| Mod 2.1a — vmd_host + vmd_guard.dll | **KANIT TAMAM** | NATIF KONAK YÜKLENDI; VMD_Check=2 (score=1000); GateIsDown=1; süreç yaşadı |
| Mod 2.1b — PowerShell/.NET konak | **KANIT TAMAM** | LoadLibrary + VMD_Check=2 + FreeLibrary OK (aynı zarf) |
| Mod 4 — vmd_realpc selftest | 0 hata | idempotent plan + rollback + TÜM METRİKLER GEÇTİ paneli |
| Mod 4 — shellprov (D11-a/D12) | KANIT TAMAM | NtOpenKey→NtSetValueKey→NtClose; 7 syscall; tek uyanışta 5 BIOS değeri |
| Mod 4 — gmeasure (D11-c) | 20 sonda üretildi | 14 KALDI (VM-desenli) + 6 GECTİ |
| conread (D20 yeni araç) | **KANITLANDI** | PID 1920'in minimize konsolundan son 14 satır okundu (exit 0) |

## Öne çıkan gerçek-VM kanıtları (VMware aileleri)

- `cpuid.hv_leaf`: CPUID 0x40000000 = **"VMwareVMware"** (w=10)
- `cpuid.ecx31_hypervisor_bit`: hipervizör bayrağı (w=8)
- `regc.svc[*]`: `Services\vmmouse` + `Services\VMTools` (w=9)
- `regc.pafish[0]`: `SOFTWARE\VMware, Inc.\VMware Tools` (pafish kanonu)
- `sys2.dev.guest_agents`: `C:\Program Files\VMware\VMware Tools\VMtoolsd.exe`
- gmeasure: BIOS "VMWARE71.00", "VMware Virtual Platform", VMware Virtual
  disk, vmxnet3, MAC OUI 00:0C:29 (VMware) — hepsi KALDI olarak etiketlendi.
- Süreç listesi: vmtoolsd + VGAuthService canlı (misafir araçları).

## CI (Azure/Hyper-V) ile karşılaştırma

| Ortam | skor | aile kanıtı | not |
| --- | --- | --- | --- |
| Linux sandbox (D18) | 0.780 | 9 | geliştirme doğrulaması |
| CI windows runner (Hyper-V) | VM kararı | ~261 metrik koştu | Azure VM |
| **Gerçek VMware (D20)** | **1.000** | **11 (FP matrisi 13)** | VMware-özel aileler (registry/artifacts/MAC/vmxnet3) burada ayaklandı |

## conread — PID konsol okuyucu (kullanıcı isteği, D20-a)

`tools/conread.cpp` (MSVC, CI artefaktında): `FreeConsole → AttachConsole(pid)
→ ReadConsoleOutputCharacterA → FreeConsole`. Minimize/arka plan pencerenin
ekran tamponunu okur; DETACHED hedef net hata kodu verir. Provada PID 1920'in
minimize konsolundan `skor=1.000 karar=VIRTUAL_MACHINE` satırı + prompt okundu.

## Bilinen sınırlar

- Mod 3 (livestep/KIRICI) bu VM'de koşulmadı: unicorn+capstone Windows
  kütüphaneleri repoda gömülü değil (Linux .so var) — CI'da Linux hattı
  kanıtlı (vmd-livestep #3 yeşil).
- `sh` zarf kuralı: alıntılı-yol ile başlayan komutlar `cmd /c` oneki ya da
  `cd /d "...bin" & arac` deseni ister; `fs.write` üzerine-yazma modundadır
  (parça dosya + `copy /b` birleştirme kullanıldı).
- Ajanın RPC'sinde ilk çağrı SUBACK yarışına girebilir (ısınma RPC'si ile
  aşıldı).

## VM'de bırakılanlar

```
C:\Users\Admib\Desktop\VMDetection\
├── bin\  vmd_scan.exe vmd_guard.dll vmd_host.exe vmd_realpc.exe vmd_test.exe conread.exe
└── logs\ mod1_*.txt mod2_*.txt mod4_*.txt mod_test50.txt conread_demo.txt ps_proof.ps1
```

Ekran kanıtı: `download/d20_gercek_vm_kanit.png` (1718×928) — masaüstünde
açık kanıt konsolu (başlık "VMD D20 KANIT") + tarama sonucu.
