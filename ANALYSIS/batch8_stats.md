# BATCH-8 İLERLEME RAPORU (2026-12-10)

## Oturum-8 döngüsü: 4 parti hedefi

Kullanıcı direktifi: tek oturumda **4 part** (PartN..PartN+3), minimum uzun süre, her 10 dakikada
otomatik GitHub push. Bu oturum Part 8 / 9 / 10 / 11'i tek tek çalıştırır.

## Batch 8 sonucu

| Göstergе | Değer |
|---|---|
| İndirilen yeni repo | 1486 (+ P3_hwid katmanı) |
| Atlanan (>25MB / başarısız) | 514 |
| İndirme hacmi | 1805 MB |
| Analiz edilen (yeni) | 1703 |
| Birikimli taranan repo | **10.410 / 187.533** |
| Teknik ailesi sayısı | 64 (tutarlı) |
| Disk (tepe / temizlik sonrası) | 60% → 23% |

## Bu partta C++ projeye aktarılan ALGORİTMALAR (eksik kapatma)

Kullanıcı "algoritma ve yöntemler açısından hâlâ eksikler var" tespitini doğru çıkardı.
Aile tablosuyla implementasyon karşılaştırılınca **4 çekirdek modül eksikti; hepsi yazıldı**:

| Yeni modül | Kapsanan aile (repo sayısı) | Getirdiği algoritma |
|---|---|---|
| `hook_scan.cpp` | iat_patch (1112), function_hooking (278), unhooking (173), memory_write_patch (56) | API girişinde E9/EB/FF25/CC inline-hook bayt taraması; Microsoft hotpatch (mov edi,edi+E9) algısı; IAT thunk hedef-modül sahiplik denetimi; diskteki taze ntdll .text ↔ bellek fark sayımı (unhook); .text CRC32 bütünlüğü |
| `env_check.cpp` | parent_process_check (214), session_terminal (12), process_enumeration (64) | Ebeveyn süreç doğrulama (explorer.exe zinciri); WTS aktif oturum sayımı; süreç anlık görüntüsünden aynı-exe kopya sayısı |
| `inject_guard.cpp` | injection (64), findwindow_scan (47) | Thread başlangıç adresi görüntü dışı mı (CreateRemoteThread+LoadLibrary imzası); bilinmeyen modül taraması; AppInit_DLLs kayıt denetimi; FindWindow analiz araç sınıf taraması |
| `anti_debug.cpp` +3 vektör | anti_anti_debug (28), seh_vectored (30), emulation_bypass (83) | NtQuerySystemInformation(SystemKernelDebuggerInformation=0x63); AddVectoredExceptionHandler + kasıtlı INT3 gezintisi; CPUID döngü gecikmesi (VM-exit maliyeti) ns/call |

Mod 1 çıktısı artık **7 metrik grubu** basıyor: VM, Anti-debug (22 vektör), Hook/IAT/Bütünlük,
Ortam/Ebeveyn/Oturum, Enjeksiyon, HWID, Multiclient engelleyici.

## Kalite kontrolleri

- `bash build_linux.sh` → temiz derleme (yalnızca pe_file.cpp'de bilinen may-be-uninitialized uyarıları)
- Mod 1 normal: exit 0 (İZİN) · Mod 1 `--second`: exit 2 (7 mekanizma ile ENGELLENDİ)
- Mod 2 `--demo`: koruma skoru 25 — "EVET, koruma kanıtları" · Mod 3 `--emu`: Unicorn koşusu,
  CreateMutexW→ERROR_ALREADY_EXISTS→ExitProcess(2) doğrulandı; `--bypass`: yeni handle → exit 0

## Döngü durumu

```
part:  1..8 tamam -> 9 (P4_multiclient indiriliyor) -> 10 -> 11 (bu oturum)
taranan: 10.410 / 187.533 (%5.5)
push:   her 10 dk otomatik (push_daemon.sh) + kilometre taşları elle
```

Sonraki part komutları:
```
python3 scripts/batch_download.py --limit 2000 --batch 10
python3 scripts/analyze_batch.py   --batch 10
```
