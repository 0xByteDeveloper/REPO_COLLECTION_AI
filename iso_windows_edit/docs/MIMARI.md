# IWX Mimarisi — Neden Orkestratör?

> "GitHub'daki tüm projeleri tek projede birleştireceğiz" — **doğru cevap: kod satır satır
> yapıştırmak değil, orkestratör.** Neden: 20+ proje farklı dillerde (Go, C#, PS, Python),
> lisansları çakışık (MIT/GPL-3.0/PolyForm/kapalı), bakımları dağınık. Yapıştırılmış 90 repo
> = bakılamaz frankenstein. Orkestratör = her projeden **algoritmayı + veriyi + kabiliyeti**
> al, tek tutarlı araçta uygula.

## Katman diyagramı

```
                 ┌────────────────────────────────────────────────┐
                 │                KULLANICI ARAYÜZÜ                │
                 │   python -m isowx (CLI) · raporlar (HTML/JSON)  │
                 └───────────────────────┬────────────────────────┘
                                         │
        ┌────────────────┬───────────────┼────────────────┬─────────────────┐
        ▼                ▼               ▼                ▼                 ▼
 ┌─────────────┐  ┌─────────────┐  ┌───────────┐  ┌─────────────┐  ┌──────────────┐
 │ TOPLAYICILAR│  │  DENETÇILER │  │ UYGULAYICI│  │  ÜRETİCİLER │  │ ENTEGRASYON  │
 │ collectors  │  │   audit/    │  │  apply/   │  │    gen/     │  │ adapters.py  │
 ├─────────────┤  ├─────────────┤  ├───────────┤  ├─────────────┤  ├──────────────┤
 │ MockView    │→ │ services    │→ │ harden    │→ │ hosts       │  │ NTLite       │
 │ PSJsonView  │  │ tasks       │  │ kill_sw   │  │ firewall    │  │ MSMG         │
 │ HiveView    │  │ policies    │  │ debloat   │  │ powershell  │  │ Winhance     │
 │ (regipy)    │  │ domains     │  │ update_blk│  │ (Apply.ps1) │  │ Sophia, WSB  │
 └─────────────┘  │ thirdparty  │  └───────────┘  └─────────────┘  │ wimlib, 7z   │
                  │ updates     │                                   └──────────────┘
                  │ fingerprints│
                  └─────────────┘
                          ▲                                    ▲
                          └──────────────┬─────────────────────┘
                                         │
                         ┌────────────────────────────┐
                         │    VERİ TABANI isowx/data  │
                         │ 1.284 WSB + 28 3.parti AD  │
                         │ 38 servis · 27 görev       │
                         │ 92 politika · 41 appx      │
                         │ 9 parmak izi               │
                         └────────────────────────────┘
```

## Temel tasarım kararları

1. **SystemView soyutlaması** — aynı denetçiler 3 ortamda çalışır:
   - `MockSystemView`: demo/test (vanilla + "Atlas benzeri editli" profilleri)
   - `PowerShellJsonView`: canlı Windows'tan `IWX-LiveAudit.ps1` çıktısı
   - `HiveView`: uygulanmış offline imaj (regipy ile kovan okuma)
   → Denetim mantığı TEK yerde; ortam farkı toplayıcıda biter.

2. **Üret-uygula, değil uygula** — IWX doğrudan sistemini değiştirmez; gözden geçirilebilir
   betikler üretir (`IWX-Apply.ps1`, `.reg`, `hosts`, `firewall.ps1`). "Bak sonra uygula."

3. **Tier sistemi** — safe/aggressive/choice/perf/extreme/update: her satır risk etiketli;
   profiller tier kümeleri. extreme (VBS) ve update (yama kesme) ASLA gizlice uygulanmaz.

4. **Veri tabanı gömülü** — WindowsSpyBlocker'ın gerçek listeleri + küratörlü matris JSON
   olarak pakette; `selfcheck` bütünlüğü doğrular. Alan adı eklemek = JSON'a satır.

5. **Parmak izi motoru** — işaret (marker) tabanlı ağırlıklı skor: file / registry /
   product_string / appx_absent. Eşikler: ≥10 "yüksek", ≥6 "olası", >0 "zayıf sinyal".
   Yanlış pozitif testi: vanilla mock'ta sıfır tespit (test_auditors.py).

## Modül haritası

| Modül | Sorumluluk | Satır bağımlılığı |
|---|---|---|
| `isowx/core/models.py` | Finding/Section/AuditReport veri modeli | yok |
| `isowx/core/collectors.py` | 3 arka uç (mock/canlı/offline) | regipy (opsiyonel) |
| `isowx/core/iso.py` | 7z/xorriso ayıklama, WIM/DISM uygulama, özelleştirme izi taraması | CLI araçları (çalışma anında) |
| `isowx/core/report.py` | tek dosya HTML + JSON rapor | yok |
| `isowx/audit/*` | 7 denetçi (tespit algoritmaları) | yalnız data |
| `isowx/apply/*` | 4 uygulayıcı (yazma/silme/düzenleme) | yalnız data |
| `isowx/gen/*` | hosts / firewall / Apply.ps1 üretimi | yalnız data |
| `isowx/integrations/adapters.py` | 12 harici aracın tespiti/delegasyonu | yok |
| `isowx/data/*` | 9 JSON veri tabanı | yok |
| `tools/` | canlı toplayıcı, offline uygulayıcı, Linux ISO hattı | PowerShell/DISM |

## Neden 3 arka uç? (senin kullanım senaryon)

1. **ISO'yu kurmadan denetle** (offline): image-audit.sh → HiveView → rapor
2. **Kurulmuş sistemi denetle** (canlı): IWX-LiveAudit.ps1 → PowerShellJsonView → rapor
3. **Editli ISO'nun kimliğini çöz** (parmak izi): her iki modda otomatik

Üçünün de çıktısı aynı rapor formatı → aynı "kalan açık" listesi → aynı uygulama paketi.
