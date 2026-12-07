"""Editli ISO/dağıtım parmak izi tarayıcısı.

Atlas / Revi / tiny11 / AME / Ghost Spectre / WinLove ve araç izlerini
(dosya, kayıt defteri, ürün adı, eksik appx sinyalleri) arar.
"""
from .. import data

# güven eşikleri: skor >= 10 'yüksek', >= 6 'olası', > 0 'zayıf sinyal'
_THRESHOLD = 6
_HIGH = 10


def scan(view) -> list:
    results = []
    for fp in data.fingerprints():
        score = 0
        matched = []
        for m in fp["markers"]:
            ok = False
            kind = m["kind"]
            if kind == "file":
                ok = view.file_exists(m["path"])
            elif kind == "registry":
                if "name" in m:
                    val = view.reg_get(m["hive"], m["path"], m["name"])
                    ok = val is not None and str(m.get("contains", "")) in str(val)
                else:
                    ok = view.reg_key_exists(m["hive"], m["path"])
            elif kind == "product_string":
                ok = m["value"].lower() in view.product_name().lower()
            elif kind == "appx_absent":
                ok = not view.appx_installed(m["value"])
            if ok:
                score += m.get("weight", 1)
                matched.append(kind)
        if score >= _HIGH:
            results.append({"distro": fp["distro"], "score": score,
                            "matched": matched, "confidence": "yüksek",
                            "open_source": fp["open_source"], "repo": fp["repo"],
                            "note": fp["note"]})
        elif score >= _THRESHOLD:
            results.append({"distro": fp["distro"], "score": score,
                            "matched": matched, "confidence": "olası",
                            "open_source": fp["open_source"], "repo": fp["repo"],
                            "note": fp["note"]})
        elif score > 0:
            results.append({"distro": fp["distro"], "score": score,
                            "matched": matched, "confidence": "zayıf sinyal",
                            "open_source": fp["open_source"], "repo": fp["repo"],
                            "note": fp["note"]})
    return results
