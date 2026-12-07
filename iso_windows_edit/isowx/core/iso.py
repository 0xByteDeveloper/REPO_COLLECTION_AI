"""ISO/WIM keşif ve ayıklama yardımcıları.

Sandbox/Linux hattı: 7z (ISO ayıklama) + wimlib-imagex (WIM apply).
Windows hattı: DISM. İkisi de yoksa net hata — sessiz yanlış yok.
"""
import shutil
import subprocess
from pathlib import Path


class IsoError(RuntimeError):
    pass


def have(tool: str) -> bool:
    return shutil.which(tool) is not None


def extract_iso(iso_path: str, dest: str) -> Path:
    """ISO'yu hedef dizine açar (7z veya xorriso; yoksa hata)."""
    dest = Path(dest)
    dest.mkdir(parents=True, exist_ok=True)
    for tool, args in (("7z", ["x", "-y", "-o" + str(dest), str(iso_path)]),
                       ("xorriso", ["-osirrox", "on", "-indev", str(iso_path),
                                    "-extract", "/", str(dest)])):
        if have(tool):
            subprocess.run([tool] + args, check=True,
                           stdout=subprocess.DEVNULL)
            return dest
    raise IsoError(
        "ISO ayıklama aracı yok: 7z veya xorriso kurulu olmalı "
        "(Ubuntu: sudo apt install p7zip-full xorriso)")


def find_image_files(root: str) -> dict:
    """Ayıklanmış ISO içindeki ilginç dosyaları bulur."""
    root = Path(root)
    out = {"install_wim": None, "install_esd": None, "boot_wim": None,
           "autounattend": None, "oem_dir": None, "sources_dir": None,
           "setup_scripts": []}
    sources = root / "sources"
    if sources.exists():
        out["sources_dir"] = str(sources)
        for name, key in (("install.wim", "install_wim"),
                          ("install.esd", "install_esd"),
                          ("boot.wim", "boot_wim")):
            p = sources / name
            if p.exists():
                out[key] = str(p)
    au = root / "autounattend.xml"
    if au.exists():
        out["autounattend"] = str(au)
    oem = sources / "$OEM$"
    if oem.exists():
        out["oem_dir"] = str(oem)
    for script in root.glob("**/Setup/Scripts/*"):
        out["setup_scripts"].append(str(script))
    return out


def apply_wim(wim_path: str, dest: str, index: int = 1) -> Path:
    """WIM/ESD içeriğini hedefe uygular (Linux: wimlib, Windows: DISM)."""
    dest = Path(dest)
    dest.mkdir(parents=True, exist_ok=True)
    if have("wimlib-imagex"):
        subprocess.run(["wimlib-imagex", "apply", str(wim_path),
                        str(index), str(dest)], check=True)
        return dest
    if shutil.which("dism") or Path(r"C:\Windows\System32\dism.exe").exists():
        subprocess.run(["dism", "/Apply-Image", "/ImageFile:" + str(wim_path),
                        f"/Index:{index}", "/ApplyDir:" + str(dest)], check=True)
        return dest
    raise IsoError(
        "WIM uygulama aracı yok: wimlib-imagex (Linux) veya DISM (Windows) gerekli. "
        "Ubuntu: sudo apt install wimtools")


def quick_scan(iso_path: str, workdir: str) -> dict:
    """ISO → ayıkla → dosya haritası + autounattend/$OEM$ içerik özeti.
    Kovan tabanlı derin denetim için sonraki adım: HiveView (regipy)."""
    iso = Path(iso_path)
    if not iso.exists():
        raise IsoError(f"ISO yok: {iso}")
    root = extract_iso(str(iso), Path(workdir) / iso.stem)
    files = find_image_files(root)
    summary = {"iso": str(iso), "extracted": str(root), "files": files,
               "customization_hints": []}
    if files["autounattend"]:
        summary["customization_hints"].append(
            "autounattend.xml VAR — katılımsız kurulum betiği var "
            "(içeriği denetle: " + files["autounattend"] + ")")
    if files["oem_dir"]:
        summary["customization_hints"].append(
            "sources/$OEM$ dizini VAR — kurulum sırasında dosya/kayıt enjekte ediyor")
    if files["setup_scripts"]:
        summary["customization_hints"].append(
            "Setup/Scripts dizini VAR — kurulum sonrası betik çalıştırıyor")
    if not any((files["install_wim"], files["install_esd"], files["boot_wim"])):
        summary["customization_hints"].append(
            "install.wim/esd bulunamadı — bu bir Windows kurulum ISO'su olmayabilir")
    return summary
