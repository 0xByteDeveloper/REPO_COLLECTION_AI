# breaker/ — Mod 3 (KIRICI) — D6 oturumu

Bu dizin Madde 3'ün gerçekleme yeridir (ProjectGuided.md §3):

```
breaker/
├── mapper/     # i4MConsoleLoader PEManualMapper.h birebir taşınması (map-diz-düzenle)
├── symbols/    # PDB/COFF/PDBless füzyonu (MVP_GOD PDBX v3)
├── lattice/    # GOD MOD durum latisi + VM dispatcher kaydı (devirt verisi)
└── devirt/     # MEGA fixpoint devirt → pseudo-C + API Monitor V2 çıktısı
```

D1'de dizin hazırlanır; gerçek kod D6'da `scripts/analysis/i4m/` çıkarımlarından ve
MVP_GOD_SSS_TIER_SIMULATION motorundan taşınır. Güvenlik ilkesi aynen korunur:
entry point/DllMain/TLS callback'ler ÇALIŞTIRILMAZ — yalnız benzetim/rapor.
