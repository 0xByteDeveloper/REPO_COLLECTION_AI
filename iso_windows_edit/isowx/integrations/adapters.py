"""isowx.integrations — harici araç entegrasyon katmanı.

'GitHub'daki tüm projeleri tek projede birleştirmek' orkestratör yaklaşımıyla:
kod kopyalamak yerine her aracın KABİLİYETİ çeker, algılar ve devreder.
Haritalama: docs/KAYNAK_ESLEME.md
"""
import os
import shutil
from pathlib import Path

# (anahtar, ad, tür, tespit ipuçları, kabiliyetler, kullanım notu)
TOOLS = [
    ("ntlite", "NTLite", "kapalı-GUI",
     [r"C:\Program Files\NTLite\NTLite.exe"],
     ["offline-bilesen-silme", "appx-sokumu", "surucu-entegrasyonu", "unattended"],
     "En derin offline imaj editörü (ücretli). IWX bunun yerini open yol açarak doldurur."),
    ("msmg", "MSMG Toolkit", "yarı-açık-CLI",
     [r"MSMG Toolkit\Toolkit.cmd"],
     ["offline-bilesen-silme", "appx-sokumu"],
     "Resmî dağıtımı kayboldu (Arastirma.md); arşiv kullanılmalı."),
    ("winreducer", "WinReducer", "kapalı-GUI",
     [r"WinReducer\WinReducer.exe"],
     ["offline-bilesen-silme"],
     "Fransız klasik; EX-100 sürümü hâlâ forumdan dağıtılır."),
    ("winhance", "Winhance (WIMUtil)", "açık-PS",
     [r"Winhance"],
     ["debloat", "iso-uretimi", "unattended"],
     "15.5k★; açık kaynak NTLite karşılığı. İlk tercih."),
    ("dismpp", "Dism++ / dism-pro", "ücretsiz-GUI",
     [r"Dism++x64.exe", r"Dism++\Dism++x64.exe"],
     ["offline-servis", "temizlik", "sürücü"],
     "Dism++ hâlâ inanılmaz; dism-pro devam projesi."),
    ("sophia", "Sophia Script", "açık-PS",
     [r"Sophia Script for Windows"],
     ["canli-ince-ayarma", "politika-matrisi"],
     "Canlı sistem tamamlayıcısı; matrisimizin önemli kaynağı."),
    ("win11debloat", "Win11Debloat", "açık-PS",
     [r"Win11Debloat"],
     ["hizli-debloat", "copilot-recall-temizligi"],
     "64.8k★ tek-satır hızlı temizlik."),
    ("wsb", "WindowsSpyBlocker", "açık-Go",
     [r"WindowsSpyBlocker.exe"],
     ["hosts-listeleri", "firewall-kurallari"],
     "Veritabanımızın (347/400/539) kaynağı; MIT."),
    ("oo", "O&O ShutUp10++", "ücretsiz-GUI",
     [r"OOSU10.exe"],
     ["gizlilik-arayuzu", "politika-yedekleme"],
     "Tek tıkla önerilen set + geri alma; denetim için iyi ikinci görüş."),
    ("wimlib", "wimlib-imagex", "açık-CLI",
     ["wimlib-imagex"],
     ["wim-mount", "wim-apply", "linux-offline"],
     "Linux'ta ISO/WIM açmanın yolu (image-audit.sh bunu kullanır)."),
    ("sevenzip", "7-Zip", "açık-CLI",
     ["7z", "7z.exe"],
     ["iso-ayiklama", "esd-wim"],
     "ISO'yu dizine açmak için; sandbox/Linux hattında kullanılır."),
    ("regipy", "regipy (Python)", "açık-PY",
     ["regipy"],
     ["offline-kovan-okuma"],
     "pip install regipy — HiveView bunu kullanır."),
]


def detect() -> list:
    """PATH ve bilinen konumlarda araçları arar."""
    found = []
    for key, name, kind, hints, caps, note in TOOLS:
        where = None
        for hint in hints:
            if shutil.which(hint):
                where = shutil.which(hint)
                break
            for base in (r"C:\Program Files", r"C:\Program Files (x86)",
                         os.path.expanduser("~"), Path.cwd()):
                cand = Path(base) / hint
                if cand.exists():
                    where = str(cand)
                    break
            if where:
                break
        found.append({"key": key, "name": name, "kind": kind,
                      "installed": bool(where), "path": where,
                      "capabilities": caps, "note": note})
    return found


def report() -> str:
    rows = detect()
    out = ["IWX entegrasyon görünümü",
           "=" * 60]
    for r in rows:
        state = "KURULU: " + str(r["path"]) if r["installed"] else "yok"
        out.append(f"  [{ 'x' if r['installed'] else ' ' }] {r['name']:24} ({r['kind']}) {state}")
        out.append(f"        kabiliyet: {', '.join(r['capabilities'])}")
    out.append("")
    out.append("Kurulu araçlar IWX akışına otomatik bağlanır (adapter katmanı);")
    out.append("hiçbiri yoksa IWX kendi ürettiği betiklerle çalışır.")
    return "\n".join(out)
