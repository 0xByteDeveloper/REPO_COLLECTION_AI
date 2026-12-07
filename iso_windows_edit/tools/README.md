# tools/ — IWX Araç Kutusu

| Dosya | Ortam | İş |
|---|---|---|
| `IWX-LiveAudit.ps1` | Windows (yönetici) | Çalışan sistemden TÜM denetim verisini toplar → `iwx-live.json` |
| `IWX-OfflineApply.ps1` | Windows (yönetici) | Mount edilmiş imaja `reg load` ile 92 politikayı yazar (offline) |
| `image-audit.sh` | Linux | ISO → 7z → wimlib → `isowx audit` uçtan uca hattı |

`IWX-Apply.ps1`, `IWX-Harden.reg`, `hosts`, `firewall.ps1` bu klasörde DEĞİL —
bunlar **üretilir** (kişiselleştirilebilir):

```bash
python3 -m isowx gen powershell --profile aggressive -o IWX-Apply.ps1
python3 -m isowx gen powershell --profile maximum --permanent -o IWX-Apply-Max.ps1
python3 -m isowx gen hosts --scope spy,extra,thirdparty -o hosts
python3 -m isowx gen firewall --include-edge -o firewall.ps1
```

## Tipik akış 1 — kendi ISO'nu kurmadan denetle (Linux)

```bash
sudo apt install p7zip-full wimtools python3
./image-audit.sh /yol/Win11.iso --profile aggressive
# → ~/.iwx-work/rapor/index.html
```

## Tipik akış 2 — kurulu sistemini denetle + kapat

```powershell
# 1) topla
powershell -ExecutionPolicy Bypass -File .\tools\IWX-LiveAudit.ps1 -OutJson iwx-live.json
# 2) raporla (Python'ın olduğu yerde)
python3 -m isowx audit iwx-live.json --profile aggressive
# 3) uygula (raporu okuduktan sonra!)
python3 -m isowx gen powershell --profile aggressive -o IWX-Apply.ps1
powershell -ExecutionPolicy Bypass -File .\IWX-Apply.ps1
# 4) kanıtla
tshark -i 1 -a duration:600 -w after-iwx.pcapng   # bkz. docs/BLOCKLIST.md > Doğrulama
```

## Tipik akış 3 — ISO'yu kurmadan değiştir (Windows)

```bat
dism /Mount-Wim /WimFile:C:\iso\sources\install.wim /Index:1 /MountDir:C:\mount
powershell -ExecutionPolicy Bypass -File .\tools\IWX-OfflineApply.ps1 -ImageDir C:\mount -Profile aggressive
dism /Unmount-Wim /MountDir:C:\mount /Commit
```
