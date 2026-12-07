# GÜVENLİK UYARILARI — Dürüst Risk Tablosu

> Bu araç güçlüdür; güçlü araç yanlış elde hasar verir. Her satır tier etiketli ve
> IWX **gizli hiçbir şey uygulamaz** — neyi kapattığını bilerek kapat.

## Risk katmanları

| Tier | Ne | Risk | IWX davranışı |
|---|---|---|---|
| safe | Telemetri/istatistik/reklam | Pratikte sıfır | Varsayılan uygulanır |
| aggressive | İşlev fedakârlığı | Belli başlı işlevler gider (tablo aşağıda) | Profille uygulanır, her satır risk notlu |
| perf | Performans | Görünür kazanç, sınırlı kayıp | aggressive profiline dahil |
| choice | Kullanıcıya bağlı | Spooler gibi "biri için hayat, biri için gereksiz" | Yalnız `--include-choice` veya maximum |
| **extreme** | VBS/HVCI kapatma | **Gerçek güvenlik kaybı**: sanallaştırma tabanlı korumalar gider | Uyarı basılır, yorum satırıyla işaretlenir |
| **update** | Update tam kilidi | **Gerçek güvenlik kaybı**: sıfır gün açıkları yamanmaz | Yalnız `maximum` profili + ayrı onay bölümü |

## "Windows Update gizli virüs mü?" — dürüst cevap

Haklı olduğun kısım: update paketleri (a) tanılama/özellik bileşenleri geri getirebilir,
(b) istemediğin uygulamaları kurabilir, (c) Microsoft'a update-telemetri gönderir,
(d) sürücü zorlaması yapabilir. IWX bunların HEPSİNİ kesmenin yolunu verir.

Riskli olan kısım: update aynı zamanda **gerçek güvenlik yamalarını** da taşır. Tam kilitleme
seçersen: tarayıcını elle güncelle (Chrome/Edge elle indirme), Defender imzalarını elle al
(`MpCmdRun.exe -SignatureUpdate` — update servisi kapalıyken de çalışır), aylık yama
günlerini takip et. **Önerilen denge:** `aggressive` profili + `ExcludeWUDriversInQualityUpdate`
(= yama gelir, sürücü zorlaması ve telemetri katmanları kapalı kalır).

## Aggressive tier işlev kayıpları (tam liste)

- Phone Link / Nearby Share (CDPUserSvc, PhoneSvc)
- Xbox bulut kaydı/oturumu, Game Pass kayıtları (Xbl*, GamingServices)
- UWP Posta uygulaması eşitleme (OneSyncSvc)
- Konum uygulamaları (lfsvc + LetAppsAccessLocation=2) — Haritalar, hava durumu konumu
- **Mikrofon/kamera/konum GLOBAL RED** (LetAppsAccess*=2): Discord/Zoom/OBS kullanıyorsan
  bu satırları atla veya uygulamaya özel izin ver (Ayarlar > Gizlilik)
- Dosya arama indeksi (WSearch), ilk açılış hızında SysMain etkisi
- Sorun gidericiler (DPS/Wdi*) — "Sorunları ayıkla" boş döner

## Geri alma (kritik)

Uygulamadan ÖNCE (IWX-Apply.ps1 otomatik yapar):
```powershell
Checkpoint-Computer -Description "IWX-oncesi"    # sistem geri yükleme noktası
reg export "HKLM\SOFTWARE\Policies" C:\pol-yedek.reg
```

Sonrası:
```powershell
# ACL kalıcı kilidi açıp servisi geri getir:
$k = "HKLM:\SYSTEM\CurrentControlSet\Services\DiagTrack"
(Get-Acl $k).Access | Where-Object {$_.AccessControlType -eq "Deny"} | ForEach-Object {
  $acl = Get-Acl $k; $acl.RemoveAccessRule($_) | Out-Null; Set-Acl $k $acl }
sc.exe config "DiagTrack" start= auto
# hosts:
copy "$env:SystemRoot\System32\drivers\etc\hosts.iwx-backup" "$env:SystemRoot\System32\drivers\etc\hosts"
# politikalar: C:\pol-yedek.reg içe aktar veya ilgili anahtarı sil
```

## Yasal ve etik çerçeve

- Yalnız **sahibi olduğun** sistem/imajlarda kullan.
- Değiştirilmiş Windows ISO'sunu **dağıtma** (lisans ihlali); kişisel kurulum serbest.
- Kapalı kaynak "editli ISO" indirme (Ghost Spectre vb.) — doğrulanamaz; resmî ISO +
  açık playbook + IWX denetimi güvenli yoldur.

## Sorumluluk

MIT lisansı: yazılım "olduğu gibi" gelir, hiçbir garanti yok. Yanlış profili uygularsan
geri alma bölümü burada. Test: 17 pytest + mock denetimler; gerçek ISO üzerinde
`reports/sample-demo` örnek çıktıyla doğrulandı.
