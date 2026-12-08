# DEEP Full-Sweep sürücüsü — DENEY ARAÇI (üretim hattında DEĞİL)

70.866 depoluk DEEP listesinin tamamını indiren, her metin dosyasının her
satırını tarayan ve packer-tespit sinyallerini (YARA/userdb/hex/magic/bölüm/
entropi) `kb/` bilgi tabanına hasat eden sürdürülebilir dalga koşucusu.

- `pipeline.py` — süpürme motoru (dalga: `--max-seconds S --workers N`;
  parça: `SWEEP_SHARD=0..3 SWEEP_SHARDS=4`; durum: `state*.jsonl` — kesintisiz sürdürülebilir)
- `run_forever.sh` — kesintisiz koşucu (dur: `touch STOP`); her dalgadan
  sonra durum yedeği alır
- `repos.tsv` — DEEP 24 kategori / 70.866 benzersiz depo listesi
  (sekme-ayrık: depo, url, kategoriler)

**Üretim hattında Python YOKTUR** (bkz. `docs/FULL_CPP_MIGRATION.md`): bu klasör
yalnızca süpürmenin yinelenebilirliği için tutulur. KB'yi imza DB'lerine
çeviren üretim aracı saf C++17'dir: `thanos_pipe harvest-build`.
Kanıt: `docs/FULL_DEEP_SWEEP.md`.
