#!/usr/bin/env python3
# d15_fp_curation.py — feed_dev.py'e FP-hijyen bloğu ekler (D15).
# Havuzda her gerçek PC'de bulunan jenerik anahtarlar ve komut-artıkları varlık-
# sondası olarak anlamsız: skor tavanları zaten korur (family cap 0.08 + 3-aile
# kuralı) ama rapor gürültüsü ve imza yoğunluğu düşer. Bloklisteye takılanlar
# beslemeden çıkarılır — sonraki parti yenilemesiyle generated_signatures.h temizlenir.
p = '/home/z/my-project/scripts/feed_dev.py'
s = open(p, encoding='utf-8').read()

anchor = 'def collect():'
insertion = '''# ------------------------------------------------------------------ D15: FP-hijyen
# Jenerik anahtarlar: her gerçek Windows PC'de mevcut — varlık-sondası olarak
# anlamsız (değer okumaları D2 kanallarında zaten yapılır). Komut-artıkları
# (PowerShell kalıntıları) repo kazıma gürültüsüdür. Havuz tazelendiğinde
# (her parti) bunlar beslemeye girmez → rapor gürültüsü azalır, imza yoğunluğu artar.
REGISTRY_FP_BLOCK = {
    # her PC'de var (değer değil varlık sinyali)
    "HARDWARE\\\\DESCRIPTION\\\\System",
    "HKLM\\\\HARDWARE\\\\DESCRIPTION\\\\System",
    "HARDWARE\\\\DESCRIPTION\\\\System\\\\CentralProcessor\\\\0",
    "HKLM\\\\HARDWARE\\\\DESCRIPTION\\\\System\\\\CentralProcessor\\\\0",
    "HARDWARE\\\\DESCRIPTION\\\\System\\\\CentralProcessor\\\\",
    "HKLM\\\\HARDWARE\\\\DESCRIPTION\\\\System\\\\CentralProcessor\\\\",
    "HARDWARE\\\\DESCRIPTION\\\\System\\\\SystemBiosVersion",
    "HKLM\\\\HARDWARE\\\\Description\\\\System\\\\SystemBiosVersion",
    "HKLM\\\\HARDWARE\\\\Description\\\\System \\\\",
    "HARDWARE\\\\DEVICEMAP\\\\Scsi",
    "HKLM\\\\SYSTEM\\\\CurrentControlSet\\\\Services",
    "SYSTEM\\\\CurrentControlSet\\\\Services",
    "HKLM\\\\SOFTWARE\\\\Microsoft\\\\Windows\\\\CurrentVersion",
    "HKLM\\\\SYSTEM\\\\CurrentControlSet\\\\Control",
}
# komut-artığı / PowersShell kalıntısı desenleri (anahtar DEĞİL)
REGISTRY_NOISE_MARKERS = (" -Name ", "Get-Item", "Get-ChildItem", " | ", "Get-CimInstance",
                          "Format-List", "Get-WmiObject", "-Match", "-Filter")


def reg_fp_noise(v):
    """D15: jenerik anahtar (her PC'de var) ya da komut-artığı → havuza GİRMEZ."""
    norm = v.replace("HKEY_LOCAL_MACHINE", "HKLM")
    if norm in REGISTRY_FP_BLOCK or v in REGISTRY_FP_BLOCK:
        return True
    for m in REGISTRY_NOISE_MARKERS:
        if m in v:
            return True
    return False


'''
assert anchor in s, 'collect anchor yok'
s = s.replace(anchor, insertion + anchor, 1)

# collect() içinde registry sayaç yoluna filtreyi bağla
old = '''        for m in rx_reg.findall(text) + rx_reg2.findall(text) + rx_reg3.findall(text):'''
new = '''        for m in rx_reg.findall(text) + rx_reg2.findall(text) + rx_reg3.findall(text):
            if reg_fp_noise(m):
                continue  # D15: jenerik/komut-artığı — havuza girmez'''
assert old in s, 'reg loop anchor yok'
s = s.replace(old, new, 1)
open(p, 'w', encoding='utf-8').write(s)
print('feed_dev.py: D15 FP-hijyen eklendi')
