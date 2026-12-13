# FIRSTSCAN_LAB
HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **23.7K repo / 577.7M satır
kaynak kodun canlı analizinden** sentezlenen VM tespit laboratuvarı.
Kaynak: firstscan.md KALAN havuzu (60.737 benzersiz evrenin öncece işlenmemiş kısmı;
parti zinciri + hardcore_vm_detect koşusu 36.308'ini yedi).
Tema: VM tespit/engelleme/bypass — CPUID, RDTSC, SIDT, WMI/SMBIOS, MAC OUI,
artefaktlar, anti-debug, hook/bypass, .vmx yamaları.

- Analiz kapsamı: 49.7K MB tarball indirildi, 1.7M kod dosyası satır satır tarandı.
- Ölçülen en yaygın kanal: `vm_strings`
- `harvest/`: analiz sırasında hasat edilen 138 gerçek VM tespit/bypass kodu (kaynak atıflı).
- `docs/ALGORITMA_KATALOGU.md`: tüm yöntem dağılımı + top repo listesi + en iyi kodlar.
- `src/`: ölçülmüş mimariye göre bios_vendor → is_vm → engine zinciri.

Kullanım: `pip install -r requirements.txt` sonra `python3 -m src.lab`.
