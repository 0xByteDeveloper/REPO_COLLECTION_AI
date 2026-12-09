#!/usr/bin/env python3
"""Vol katalog madenciliği + master kuyruk kurulumu (v2.4).

Kullanıcı talimatı: ".md'deki TÜM repoları tarayacağız fakat sistematik —
~2000'lik batch'lerle indir, tek tek analiz et, C++ GOD MOD projemizi
besle, sil, tekrar indir."

Bu betik:
1. CAPTCHA_COZ altındaki 25 Vol .md'sini GitHub'dan indirir
2. Her satırdaki github.com/owner/repo linklerini çıkarır (40.000+ / Vol)
3. Catalog setini kurar; evren (repos_all.jsonl) ile full_name bazlı
   birleştirir; katalogda olup evrende olmayan repoları keşfeder
4. repos_master.jsonl yazar: önce KATALOG (kullanıcının önceliği),
   sonra evren — her satır {n, s, src} biçiminde
5. god_harvest.build_queue() bu dosyayı okuyacak şekilde UNIVERSE'i
   gösterir (env ile ya da mevcut dosya adıyla uyumlu)
"""
import json
import os
import re
import sys
import urllib.request

ROOT = "/home/z/my-project"
VOL_DIR = f"{ROOT}/captcha_data/vols"
UNIVERSE = f"{ROOT}/captcha_data/repos_all.jsonl"
MASTER = f"{ROOT}/captcha_data/repos_master.jsonl"
TOKEN = open(f"{ROOT}/.ghtoken").read().strip()
API = ("https://api.github.com/repos/0xByteDeveloper/REPO_COLLECTION_AI/"
       "contents/CAPTCHA_COZ")

VOL_NAMES = [f"Captcha_Coz_Vol_{i:02d}.md" for i in range(1, 27)]
RX = re.compile(r"github\.com/([A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+?)(?:\.git)?[)\s]")


def fetch_vol(name: str) -> str:
    """Vol .md içeriğini indir (cache'li)."""
    local = os.path.join(VOL_DIR, name.replace("Captcha_Coz_", "Vol_")
                         .replace(".md", ".md"))
    if os.path.exists(local) and os.path.getsize(local) > 1000:
        return open(local, encoding="utf-8").read()
    req = urllib.request.Request(
        f"{API}/{name}?ref=main",
        headers={"Authorization": f"Bearer {TOKEN}",
                 "User-Agent": "vol-miner",
                 "Accept": "application/vnd.github.raw"})
    with urllib.request.urlopen(req, timeout=120) as r:
        text = r.read().decode("utf-8", errors="replace")
    os.makedirs(VOL_DIR, exist_ok=True)
    with open(local, "w", encoding="utf-8") as f:
        f.write(text)
    return text


def main():
    # 1) tüm Vol'ları indir, linkleri topla
    catalog = {}   # full_name -> stars (varsa)
    star_rx = re.compile(r"\(([\d.]+)\s+yıldız")
    for name in VOL_NAMES:
        try:
            text = fetch_vol(name)
        except Exception as e:  # noqa: BLE001
            print(f"{name}: FETCH FAIL {e.__class__.__name__}", flush=True)
            continue
        n = 0
        for line in text.splitlines():
            m = RX.search(line)
            if not m:
                continue
            full = m.group(1)
            # .git sonekini temizle
            if full.endswith(".git"):
                full = full[:-4]
            n += 1
            sm = star_rx.search(line)
            stars = 0
            if sm:
                try:
                    stars = int(float(sm.group(1).replace(".", "")))
                except ValueError:
                    stars = 0
            # en yüksek yıldızı tut
            if full not in catalog or stars > catalog[full]:
                catalog[full] = stars
        print(f"{name}: {n} link", flush=True)

    print(f"\nkatalog toplam unique: {len(catalog)}")

    # 2) evren yükle
    universe = {}
    for line in open(UNIVERSE):
        try:
            r = json.loads(line)
        except json.JSONDecodeError:
            continue
        universe[r["n"]] = r.get("s", 0)

    # 3) master kuyruk: önce katalog (yıldız sıralı), sonra evren
    only_catalog = [n for n in catalog if n not in universe]
    print(f"katalogda olup evrende OLAN: {len(catalog) - len(only_catalog)}")
    print(f"katalogda olup evrende YOK (yeni keşif): {len(only_catalog)}")

    rows = []
    for n, s in sorted(catalog.items(), key=lambda x: -x[1]):
        rows.append({"n": n, "s": s, "src": "catalog"})
    for n, s in sorted(universe.items(), key=lambda x: -x[1]):
        if n not in catalog:
            rows.append({"n": n, "s": s, "src": "universe"})

    with open(MASTER, "w") as f:
        for r in rows:
            f.write(json.dumps(r) + "\n")
    print(f"repos_master.jsonl: {len(rows)} kayıt "
          f"(catalog {sum(1 for r in rows if r['src']=='catalog')}, "
          f"universe {sum(1 for r in rows if r['src']=='universe')})")


if __name__ == "__main__":
    sys.exit(main())
