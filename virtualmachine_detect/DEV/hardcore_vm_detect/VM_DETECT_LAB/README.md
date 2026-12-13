# VM_DETECT_LAB
HARDCORE_EAT (gh_hardcore.py, MOD-14) tarafından **1.7K repo / 141.0M satır
kaynak kodun canlı analizinden** sentezlenen VM tespit laboratuvarı.
Tema: VM tespit/engelleme/bypass — CPUID, RDTSC, SIDT, WMI/SMBIOS, MAC OUI,
artefaktlar, anti-debug, hook/bypass, .vmx yamaları.

- Analiz kapsamı: 6.1K MB tarball indirildi, 555.3K kod dosyası satır satır tarandı.
- Ölçülen en yaygın kanal: `vm_strings`
- `harvest/`: analiz sırasında hasat edilen 150 gerçek VM tespit/bypass kodu (kaynak atıflı).
- `docs/ALGORITMA_KATALOGU.md`: tüm yöntem dağılımı + top repo listesi + en iyi kodlar.
- `src/`: ölçülmüş mimariye göre bios_vendor → is_vm → engine zinciri.

Kullanım: `pip install -r requirements.txt` sonra `python3 -m src.lab`.
