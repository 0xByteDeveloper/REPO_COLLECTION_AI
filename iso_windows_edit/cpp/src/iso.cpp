// iso.cpp — ISO/WIM hattı: ayıkla, keşfet, uygula, ESD→WIM, ISO yeniden üret
// Linux: 7z/xorriso + wimlib · Windows: DISM + oscdimg (Winhance/WIMUtil akışı)
#include "modules.hpp"

namespace iwx {
namespace iso {

static bool run(const std::string& cmd) {
    std::cout << "[iso] " << cmd << std::endl;
    return std::system(cmd.c_str()) == 0;
}

fs::path extract(const fs::path& iso, const fs::path& dest) {
    if (!fs::exists(iso))
        throw std::runtime_error("ISO yok: " + iso.string());
    std::error_code ec;
    fs::create_directories(dest, ec);
    std::string is = iso.string(), ds = dest.string();
    if (util::have_tool("7z")) {
        if (!run("7z x -y -o\"" + ds + "\" \"" + is + "\""))
            throw std::runtime_error("7z ayıklama başarısız");
    } else if (util::have_tool("xorriso")) {
        if (!run("xorriso -osirrox on -indev \"" + is + "\" -extract / \"" + ds + "\""))
            throw std::runtime_error("xorriso ayıklama başarısız");
    } else {
        throw std::runtime_error(
            "ISO ayıklama aracı yok: 7z (p7zip-full) veya xorriso kur (Ubuntu: "
            "sudo apt install p7zip-full xorriso)");
    }
    return dest;
}

struct ImageFiles {
    fs::path install_wim, install_esd, boot_wim, autounattend, oem_dir;
    std::vector<fs::path> setup_scripts;
    bool has_any() const {
        return !install_wim.empty() || !install_esd.empty() || !boot_wim.empty();
    }
};

ImageFiles find_image_files(const fs::path& root) {
    ImageFiles out;
    fs::path sources = root / "sources";
    if (fs::exists(sources / "install.wim")) out.install_wim = sources / "install.wim";
    if (fs::exists(sources / "install.esd")) out.install_esd = sources / "install.esd";
    if (fs::exists(sources / "boot.wim")) out.boot_wim = sources / "boot.wim";
    if (fs::exists(root / "autounattend.xml")) out.autounattend = root / "autounattend.xml";
    if (fs::exists(sources / "$OEM$")) out.oem_dir = sources / "$OEM$";
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, ec);
         it != fs::recursive_directory_iterator(); it.increment(ec)) {
        if (ec) break;
        if (it->is_directory(ec)) continue;
        std::string p = it->path().string();
        if (util::contains(util::to_lower(p), "\\setup\\scripts\\") ||
            util::contains(util::to_lower(p), "/setup/scripts/"))
            out.setup_scripts.push_back(it->path());
    }
    return out;
}

std::string wim_info(const fs::path& wim) {
    if (util::have_tool("wimlib-imagex"))
        return util::run_capture("wimlib-imagex info \"" + wim.string() + "\"");
#ifdef _WIN32
    return util::run_capture("dism /Get-WimInfo /WimFile:" + wim.string());
#endif
    return "(wimlib-imagex yok — 'sudo apt install wimtools')";
}

fs::path apply_wim(const fs::path& wim, const fs::path& dest, int index) {
    std::error_code ec;
    fs::create_directories(dest, ec);
    std::string ws = wim.string(), ds = dest.string();
    if (util::have_tool("wimlib-imagex")) {
        if (!run("wimlib-imagex apply \"" + ws + "\" " + std::to_string(index) +
                 " \"" + ds + "\""))
            throw std::runtime_error("wimlib apply başarısız");
        return dest;
    }
#ifdef _WIN32
    if (!run("dism /Apply-Image /ImageFile:" + ws + " /Index:" +
             std::to_string(index) + " /ApplyDir:" + ds))
        throw std::runtime_error("DISM apply başarısız");
    return dest;
#endif
    throw std::runtime_error(
        "WIM uygulama aracı yok: wimlib-imagex (Linux, wimtools) veya DISM (Windows)");
}

fs::path esd_to_wim(const fs::path& esd, const fs::path& wim_out) {
    // ESD (LZMS) → WIM (LZX) dönüşümü: wimlib export (UUP dump hattının temeli)
    if (!util::have_tool("wimlib-imagex"))
        throw std::runtime_error("wimlib-imagex gerekli (wimtools)");
    if (!run("wimlib-imagex export \"" + esd.string() + "\" all \"" +
             wim_out.string() + "\" --compress=LZX"))
        throw std::runtime_error("ESD→WIM dönüşümü başarısız");
    return wim_out;
}

fs::path capture_wim(const fs::path& src_dir, const fs::path& wim_out,
                     const std::string& name) {
    if (!util::have_tool("wimlib-imagex"))
        throw std::runtime_error("wimlib-imagex gerekli");
    if (!run("wimlib-imagex capture \"" + src_dir.string() + "\" \"" +
             wim_out.string() + "\" \"" + name + "\""))
        throw std::runtime_error("WIM capture başarısız");
    return wim_out;
}

fs::path capture_live(const fs::path& wim_out, const std::string& name) {
    // MEVCUT YÜKLÜ WINDOWS'U ISO için yakala (yöntemler.md §13.2)
    // Windows: dism /Capture-Image (online capture — açık dosyalar "kirli" olur;
    //          mükemmel kopya için WinPE'den boot edip aynı komut).
    // wimlib de olur (Linux'tan NTFS bağlanınca).
#ifdef _WIN32
    if (!run("dism /Capture-Image /ImageFile:\"" + wim_out.string() +
             "\" /CaptureDir:C:\\ /Name:\"" + name + "\" /Compress:recovery"
             " /ExcludeDirectory:C:\\Windows\\Temp"
             " /ExcludeDirectory:C:\\$Recycle.Bin"
             " /ExcludeDirectory:C:\\pagefile.sys"
             " /ExcludeDirectory:C:\\hiberfil.sys"
             " /ExcludeDirectory:C:\\swapfile.sys"))
        throw std::runtime_error(
            "dism online capture başarısız — WinPE'den boot edip "
            "dism /Capture-Image /CaptureDir:C: dene (yöntemler.md §13.2)");
    return wim_out;
#else
    (void)name;
    if (util::have_tool("wimlib-imagex")) {
        std::cerr << "NOT: Linux'tan CANLI C:\\ yakalanamaz (NTFS bağla: "
                     "ntfs-3g /dev/sdXN /mnt/win) sonra:\n"
                     "  iwx iso capture /mnt/win \"" + wim_out.string() +
                     "\" — Windows'ta ise dism /Capture-Image kullanılır\n";
    }
    throw std::runtime_error(
        "capture-live yalnızca Windows'ta (dism) — Linux'ta önce imajı bağla");
#endif
}

fs::path rebuild_iso(const fs::path& src_dir, const fs::path& iso_out) {
    // Windows: oscdimg (AIK/ADK) · Linux: xorriso (Winhance WIMUtil eşdeğeri)
#ifdef _WIN32
    if (util::have_tool("oscdimg"))
        run("oscdimg -m -o -u2 -udfver102 -bootdata:2#p0,e,b\"" +
            (src_dir / "boot" / "etfsboot.com").string() + "\"#pEF,e,b\"" +
            (src_dir / "efi" / "microsoft" / "boot" / "efisys.bin").string() +
            "\" \"" + src_dir.string() + "\" \"" + iso_out.string() + "\"");
    else
        throw std::runtime_error("oscdimg yok (Windows ADK kur)");
#else
    if (util::have_tool("xorriso"))
        run("xorriso -as mkisofs -iso-level 4 -joliet-long -eltorito-boot "
            "boot/etfsboot.com -no-emul-boot -boot-load-size 8 "
            "-eltorito-alt-boot -e efisys.bin -no-emul-boot -isohybrid-mbr "
            "/usr/lib/ISOLINUX/isohdpfx.bin -V IWX_ISO -o \"" +
            iso_out.string() + "\" \"" + src_dir.string() + "\"");
    else
        throw std::runtime_error("xorriso yok (sudo apt install xorriso)");
#endif
    return iso_out;
}

// quick_scan: ISO → ayıkla → özet JSON (editli ISO kestirme tespiti)
JsonPtr quick_scan(const fs::path& iso, const fs::path& workdir) {
    fs::path root = extract(iso, workdir / iso.stem());
    auto files = find_image_files(root);

    auto out = std::make_shared<Json>();
    out->type = Json::Type::Obj;
    auto put = [&](const std::string& k, const std::string& v) {
        auto j = std::make_shared<Json>(); j->type = Json::Type::Str; j->str = v;
        out->obj.emplace_back(k, j);
    };
    put("iso", iso.string());
    put("extracted", root.string());
    put("install_wim", files.install_wim.string());
    put("install_esd", files.install_esd.string());
    put("boot_wim", files.boot_wim.string());

    auto hints = std::make_shared<Json>();
    hints->type = Json::Type::Arr;
    auto hint = [&hints](const std::string& text) {
        auto j = std::make_shared<Json>(); j->type = Json::Type::Str; j->str = text;
        hints->arr.push_back(j);
    };
    if (!files.autounattend.empty())
        hint("autounattend.xml VAR — katılımsız kurulum betiği (içeriği denetle)");
    if (!files.oem_dir.empty())
        hint("sources/$OEM$ VAR — kurulum sırasında dosya/kayıt enjekte ediyor");
    if (!files.setup_scripts.empty())
        hint("Setup/Scripts VAR — kurulum sonrası betik çalıştırıyor: " +
             std::to_string(files.setup_scripts.size()) + " dosya");
    if (!files.has_any())
        hint("install.wim/esd yok — Windows kurulum ISO'su olmayabilir");
    out->obj.emplace_back("customization_hints", hints);
    return out;
}

}  // namespace iso
}  // namespace iwx
