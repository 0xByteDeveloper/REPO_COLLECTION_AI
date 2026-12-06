// DEEP — Kategori bilgi tabanları (Türkçe öğretici içerik).
// Sıra, unpackerlist.md kategori sırasıyla birebir aynıdır (0..23):
//  0 VMProtect | 1 Themida/WinLicense | 2 Enigma | 3 ConfuserEx | 4 Eazfuscator
//  5 .NET Reactor | 6 SmartAssembly | 7 de4dot & .NET | 8 UPX | 9 Klasik PE
// 10 Generic PE/Emulator | 11 Packer Tespit | 12 Android/Mobil | 13 PyInstaller
// 14 Electron/asar | 15 JavaScript | 16 Java/JVM | 17 AutoIt | 18 Kurulum
// 19 wxapkg | 20 Firmware/IoT | 21 Serbest-Devirt | 22 Serbest-Oyun | 23 Serbest-Diğer
#pragma once

namespace deep {
namespace kb {

struct KbEntry {
    const char* what;  // Bu koruma/kategori nedir?
    const char* how;   // Bu ailedeki unpacker'lar genellikle nasıl çalışır?
    const char* ver;   // Tipik sürüm kapsamı notu
};

inline const KbEntry ENTRIES[24] = {
    // 0 - VMProtect
    {
        "VMProtect, x86/x64 kodu kendi sanal makinesinin (VM) bytecode'una "
        "çeviren ticari bir PE koruyucusudur. Fonksiyonlar 'virtualize' "
        "edilerek orijinal talimatlar ortadan kalkar; ayrıca mutation, "
        "packer, anti-debug ve lisanslama katmanları içerir.",
        "Unpacker'lar iki ana yöntem izler: (1) Statik devirtualizasyon — VM "
        "handler'ları çözümlenip bytecode orijinal x86/x64 koda geri "
        "'lift' edilir (NoVmp, VTIL tabanlı araçlar). (2) Dinamik dump — kod "
        "OEP'ye (Original Entry Point) kadar çalıştırılır, bellek dump edilir "
        "ve bozulan import tablosu (IAT) yeniden inşa edilir. Watermark tespit "
        "araçları (DetectVMP ailesi) korumanın sürümünü ima eden imzaları arar.",
        "2.x (eski nesil), 3.0–3.10 (yaygın). 3.x sürümlerinde "
        "devirtualizasyon desteği en gelişmiş durumdadır."
    },
    // 1 - Themida / WinLicense
    {
        "Themida, Oreans firmasının ticari PE koruyucusudur: kod mutasyonu, "
        "sanallaştırma, import gizleme, anti-debug/anti-dump ve CRC bütünlük "
        "kontrollerini bir arada sunar. WinLicense aynı motora lisans yönetimi "
        "ekler; Code Virtualizer ise sanallaştırma kısmını ayrı ürün olarak "
        "satar.",
        "Klasik yöntem dinamiktir: hedef OEP'ye kadar çalıştırılır, bellek "
        "dump edilir, gizlenen IAT yeniden oluşturulur ve kod mutasyonları "
        "temizlenir (unlicense aracı Themida/WinLicense 2.x–3.x için bunu "
        "otomatikleştirir). unthemidator gibi yeni nesil araçlar 3.0–4.0 "
        "sürümlerinde dump fix ve section onarımı yapar. Anti-debug bypass'i "
        "için x64dbg scriptleri de yaygındır.",
        "Themida 1.x–4.x, WinLicense 2.x–3.x ve Code Virtualizer ailesi "
        "kapsanır."
    },
    // 2 - Enigma Protector
    {
        "Enigma Protector, ticari bir Windows PE koruyucusudur; sanal box "
        "(EVB) ile dosya paketleme, kayıt şifreleme, anti-debug ve lisanslama "
        "sağlar. Enigma Virtual Box (EVB) ücretsiz paketleyici kısmıdır.",
        "EVB ile paketlenmiş programlar evbunpack gibi araçlarla açılabilir: "
        "sanal dosya sistemi çözümlenip gömülü dosyalar diskte yeniden "
        "oluşturulur. Tam Enigma koruması için OEP bulma + dump + IAT onarımı "
        "geleneksel zinciri kullanılır.",
        "Enigma Protector 5.x–7.x ve Enigma Virtual Box tüm sürümleri."
    },
    // 3 - ConfuserEx
    {
        "ConfuserEx, yck1509 tarafından yazılmış açık kaynak .NET "
        "koruyucusudur: string/constant şifreleme, control-flow obfuscation, "
        "anti-tamper, anti-debug ve opsiyonel KoiVM sanallaştırması içerir. "
        "Topluluk forkları (mkaring, neo-ConfuserEx) 2.x neslini oluşturur.",
        "Unpacker'lar genelde de4dot motoru üzerine inşa edilir: anti-tamper "
        "kaldırılır, şifreli string/constant tabloları çözülür, control-flow "
        "düzleştirilir ve semboller geri adlandırılır. Dinamik unpacker'lar "
        "assembly'yi bellekte açılmış haliyle dump eder. KoiVM koruması için "
        "ayrı devirtualizer'lar vardır.",
        "ConfuserEx 1.0.0 (orijinal) ve topluluk sürümü 2.x dağıtımları."
    },
    // 4 - Eazfuscator.NET
    {
        "Eazfuscator.NET, ticari bir .NET obfuscator'dur; yüksek seviye "
        "optimizasyon, string şifreleme ve özellikle 3.x sonrası kod "
        "sanallaştırma (VM) özellikleriyle tanınır.",
        "EazFixer/EazDevirt tarzı araçlar önce şifreli string'leri çözer, "
        "sonra sanallaştırılmış metodları VM bytecode'undan geri iltif eder "
        "(IL seviyesi devirtualizasyon). Analiz genelde dnSpy/dnlib ile "
        "yürütülür.",
        "Eazfuscator.NET 3.x–2020'ler arası sürümler."
    },
    // 5 - .NET Reactor
    {
        ".NET Reactor, Eziriz firmasının ticari .NET koruyucusudur: string "
        "encryption, control-flow, NecroBit (kod gizleme), anti-tamper ve "
        "native kod derleme seçenekleri sunar.",
        "NETReactorSlayer gibi birkaç aşamalı araçlar string şifrelerini "
        "çözer, control-flow temizler ve NecroBit katmanını söker. Genel "
        "yöntem: dump et, de4dot ile temizle, dnSpy ile analiz et.",
        ".NET Reactor 4.x–6.x sürümleri."
    },
    // 6 - SmartAssembly
    {
        "SmartAssembly, Redgate'in .NET obfuscator'idir: isim karıştırma, "
        "string şifreleme, dependencies gömme ve otomatik hata raporlama "
        "içerir.",
        "de4dot, SmartAssembly desenlerini yerleşik olarak tanır ve çoğu "
        "sürümü otomatik temizler; string şifreleri dinamik çözümlenip "
        "semboller geri adlandırılır.",
        "SmartAssembly 6.x–7.x."
    },
    // 7 - de4dot & .NET Deobfuscator
    {
        "Bu kategori .NET ekosisteminin genel amaçlı deobfuscator/debugger/"
        "decompiler araçlarını kapsar: de4dot (otomatik tanıma + temizlik), "
        "dnSpy ve dnSpyEx (debugger + assembly editor), ILSpy/dotPEEK "
        "(decompiler), dnlib (kütüphane). Dotfuscator, Agile.NET, Spices.NET, "
        "ILProtector, KoiVM gibi korumaların çözümleri de burada toplanır.",
        "de4dot bilinmeyen obfuscator'ları imzadan tanır, string şifreleme "
        "rutinlerini bulup çözer, control-flow düzleştirir ve adlandırmayı "
        "geri kazanır. Debugger tabanlı akışta dnSpy ile dinamik string dump "
        "yapılır; dnlib üzerine yazılan özel araçlar korumaya özel aşamalar "
        "ekler.",
        "de4dot 3.x/4.x, dnSpy v6.1+, dnSpyEx güncel dallar, ILSpy 7.x–9.x."
    },
    // 8 - UPX
    {
        "UPX (Ultimate Packer for eXecutables), açık kaynak ve endüstrinin en "
        "yaygın PE/ELF/Mach-O sıkıştırıcısıdır. Kendisi koruma değil "
        "sıkıştırma sağlar ama resmi 'upx -d' ile açılamaz hale getirilmiş "
        "(magic/imza değiştirilmiş) varyantları unpacker araçlarını doğurur.",
        "Sağlıklı UPX imajları doğrudan 'upx -d' ile açılır. Bozulmuş/"
        "işaretlenmiş varyantlarda unpacker aracı PE header'ındaki UPX "
        "imzalarını (magic bytes, l_info/p_info yapısı) onarır ya da "
        "sıkıştırılmış akışı manuel açar. UPX-Patcher tarzı araçlar imza "
        "değişikliğini geri alır.",
        "UPX 1.x–5.x tüm ana sürümler."
    },
    // 9 - Klasik PE Protector/Packer
    {
        "2000'lerin klasik PE koruyucuları: ASProtect, ASPack, Armadillo, "
        "ExeCryptor, MoleBox, PECompact, UPack, NSPack, tElock, MPRESS, "
        "Obsidium ve medya korumaları SafeDisc, SecuROM, StarForce, "
        "HackShield. Çoğu artık tarihsel önem taşıyor ama eski binary'leri "
        "analiz etmek hâlâ gerekiyor.",
        "Klasik zincir: OEP'yi bul (ESP trick, run trace), kodu dump et, "
        "IAT'i ImpRec tarzı araçla onar, gerekiyorsa section'ları düzle. "
        "Emülasyon ve bypass araçları (SafeDiscShim, SecuROMLoader) korumayı "
        "çalışma zamanında etkisiz hale getirir.",
        "ASProtect 1.x–2.x, Armadillo 3.x–7.x, SafeDisc 2.x–4.x, SecuROM "
        "4.x–8.x gibi klasik sürüm aralıkları."
    },
    // 10 - Generic PE Unpacker / Emulator
    {
        "Belirli bir koruyucu markasına bağlı olmayan genel amaçlı "
        "unpacker'lar ve emulator tabanlı analiz ortamları: Unipacker, "
        "Qiling, Speakeasy, ImpRec tarzı IAT onarıcıları, OEP bulucular, "
        "polyPack çözümleri.",
        "Emulator tabanlı araçlar PE dosyasını sanal CPU'da çalıştırır; "
        "packer kendini açınca OEP tespit edilir ve bellek durumu kaydedilir. "
        "Bu, bilinmeyen/yeni packer'larda otomatikleşmiş 'generic unpacking' "
        "sağlar. Qiling/Speakeasy ayrıca malware davranış analizi için "
        "kullanılır.",
        "Marka bağımsız; PE32/PE32+ (x86/x64) ve bazı ELF/Mach-O hedefleri."
    },
    // 11 - Packer Tespit & Analiz
    {
        "Bir binary'nin hangi packer/protector ile korunduğunu imza ve "
        "sezgisel analizle tespit eden araçlar: PEiD (klasik), Detect It Easy "
        "(DIE), PackID, packing-box ailesi.",
        "Entry point entropy, section isimleri, imza veritabanları ve "
        "istatistiksel analizlerle packer kimliği ve sürümü tahmin edilir. "
        "Unpack öncesi doğru aracı seçmek için ilk adımdır.",
        "PE32/PE32+, ELF, Mach-O; klasik ve modern packer imza setleri."
    },
    // 12 - Android / Mobil
    {
        "Android paketleyicileri (360 Jiagu, Bangcle, İjiami, Tencent Legu, "
        "Baidu, Yidun, Dingxiang, Tongfudun) dex dosyalarını şifreler ve "
        "çalışma zamanında dinamik olarak yükler. Bu kategori dex dump "
        "araçlarını (BlackDex, Youpk, DexHunter, FART, frida-dexdump), "
        "jadx/Apktool gibi APK çözümleyicileri ve iOS IPA 脱壳 araçlarını "
        "kapsar.",
        "Ana yöntem: uygulama çalışırken bellekte gerçek dex açıldığı anda "
        "dump etmek. BlackDex bu işi process'i fork edip ART runtime'ı "
        "kullanarak yapar; FART/Youpk özel ROM ile otomatikleştirir; "
        "frida-dexdump Frida enjeksiyonuyla ClassLoader'dan dex'leri çeker. "
        "Dump sonrası jadx ile Java kaynak koda dönüşüm yapılır.",
        "Android 5.0–14 arası ART sürümleri; bütün önemli Çin paketleyici "
        "aileleri ve iOS IPA (dump/decrypt) araçları."
    },
    // 13 - PyInstaller / Python Bytecode
    {
        "PyInstaller/py2exe ile paketlenmiş Python programları, gömülü .pyc "
        "bytecode'larını bir arşivde taşır. PyArmor gibi ticari korumalar "
        "bytecode'u şifreler. Bu kategori arşiv çıkarıcıları (pyinstxtractor, "
        "pydumpck) ve decompiler'ları (pycdc, uncompyle6, decompyle3, "
        "pylingual) bir arada tutar.",
        "pyinstxtractor PYZ arşivini ve gömülü modülleri dışarı çıkarır; "
        "ardından pycdc/uncompyle6 .pyc dosyalarını Python kaynak koduna geri "
        "çevirir. PyArmor korumasında bypass araçları key/rutin çözümlemesi "
        "yapar.",
        "PyInstaller 2.x–6.x, Python 2.3–3.12 bytecode sürümleri, py2exe."
    },
    // 14 - Electron / asar / Node.js
    {
        "Electron uygulamaları kaynaklarını app.asar arşivinde tutar; "
        "bytenode (V8 bytecode), Hermes bytecode (React Native) ve vercel/pkg "
        "ile paketlenmiş Node.js uygulamaları ek koruma katmanları ekler.",
        "asar arşivi çıkarılır (asar araç ailesi), ardından JavaScript "
        "kaynakları okunur. bytenode ile derlenmiş modüllerde V8 bytecode'u "
        "analiz edilir/decompile edilir; Hermes bytecode'u için hbctool/"
        "hermes-dec kullanılır. vercel/pkg paketlerinden kaynak kurtarılır.",
        "Electron 4.x–30+, bytenode 1.x, Hermes bytecode sürümleri 55–96."
    },
    // 15 - JavaScript Deobfuscator
    {
        "obfuscator.io ve benzeri JS obfuscator'ların ürünlerini temizleyen "
        "araçlar: Synchrony, webcrack, de4js, Restringer, JSFuck çözücüleri "
        "ve webpack bundle kurtarıcıları.",
        "String array'ler çözülür, control-flow akışı düzleştirilir, dead "
        "code atılır, minify geri formatlanır; webcrack webpack bundle'ı "
        "orijinal modüllerine ayırır. Sonuç okunabilir, analiz edilebilir "
        "JavaScript kaynağıdır.",
        "obfuscator.io 0.x–4.x, JSFuck, minified/bundled JS."
    },
    // 16 - Java / JVM Deobfuscator
    {
        "Java bytecode deobfuscator ve decompiler ekosistemi: Krakatau, "
        "Allatori/Zelix çözücüleri, Recaf (modern bytecode editor), Enigma "
        "remapper, jd-gui, Fernflower, bytecode-viewer, baksmali, Procyon.",
        "Obfuscator'ların bozduğu isimler (a/b/c) mapping dosyalarıyla geri "
        "kazanılır; string şifreleri dinamik çözümlenir; control-flow "
        "düzleştirilir. Decompiler'lar class dosyalarını Java kaynak koduna "
        "çevirir; remapper'lar jar geneli yeniden adlandırma yapar.",
        "Java 5–21 bytecode, smali/dex (Android ara katman) dahil."
    },
    // 17 - AutoIt / Script Packer
    {
        "AutoIt ile derlenmiş exe'ler script'i gömülü taşır; aynı mantık "
        "diğer script packer'larda (Bat2Exe vb.) da geçerlidir.",
        "exe2aut/myAut2Exe tarzı araçlar gömülü script'i ve kaynakları (AU3, "
        "ikonlar) geri çıkarır; Universal AutoIt Extractor ailesi birçok "
        "varyantı otomatik tanır.",
        "AutoIt v3 tüm alt sürümler (3.2.x–3.3.x ana hedefler)."
    },
    // 18 - Kurulum Çıkarıcı
    {
        "Kurulum paketlerinden içerik çıkaran araçlar: innounp (Inno Setup), "
        "innoextract, unshield (InstallShield CAB), lessmsi (MSI), NSIS "
        "çıkarıcıları ve InstallSlice gibi katmanlı kurulumlar için "
        "çözümler.",
        "Kurulum motorunun kendi arşiv formatı (InnoSetup data, "
        "InstallShield CAB, MSI tablosu, NSIS lzma/solid blokları) "
        "çözümlenerek dosyalar oldukları gibi dışarı yazılır; böylece "
        "kurulumsuz inceleme ve yeniden paketleme mümkün olur.",
        "Inno Setup 4.x–6.x, InstallShield 5.x–2020, MSI, NSIS 2.x–3.x."
    },
    // 19 - WeChat Mini-Program (wxapkg)
    {
        "WeChat mini-program'ların .wxapkg paketlerini geri dönüştüren Çin "
        "ekosistemi araçları: KillWxapkg, wxappUnpacker, wux1an/wxapkg "
        "ailesi.",
        "wxapkg kabineti açılır, WXML/WXSS/JS dosyaları paketlenmiş "
        "temsilden geri inşa edilir; bazı paketler şifreli gelir, anahtar "
        "türetmeleriyle çözülür. Sonuç, tam kaynak kodlu bir mini-program "
        "projesidir.",
        "WeChat mini-program tüm paket sürümleri (şifreli/şifresiz)."
    },
    // 20 - Firmware / IoT Çıkarıcı
    {
        "Router, kamera, IoT ve gömülü sistem firmware'larını açan araçlar: "
        "binwalk (imza taraması + çıkarma), boot.img/recovery.img araç "
        "ailesi, RouterOS yedek çözücüleri, ROM paket açıcıları.",
        "binwalk firmware içindeki sıkıştırılmış dosya sistemlerini "
        "(squashfs, cramfs, jffs2) imzalarından bulur ve çıkarır; Android "
        "img araçları boot/recovery image'larını kernel+ramdisk olarak "
        "ayıştırır. Sonrasında dosya sistemi analizi yapılır.",
        "RouterOS, türlü MIPS/ARM firmware'ları, Android boot img'leri."
    },
    // 21 - Serbest — Devirt / Bilinmeyen VM
    {
        "Belirli bir koruyucu markasına bağlı olmayan, kendi yazılmış/"
        "bilinmeyen sanal makine korumalarını çözmeye yönelik projeler: VTIL "
        "araçları (Mergen, VMDragonSlayer), handler dumper'ları, opcode "
        "liftleyicileri, özel devirt araştırmaları.",
        "VM dispatcher ve handler tablosu tespit edilir; her handler'ın "
        "semantiği çözülüp bytecode, VTIL gibi ara bir temsile 'lift' "
        "edilir, ardından orijinal assembly yeniden üretilir. Oyun "
        "sanallaştırıcılarında (Denuvo tarzı VM'ler dahil) aynı yöntem "
        "kullanılır.",
        "Marka bağımsız — custom VM'ler, opcode setleri araştırmaya göre "
        "değişir."
    },
    // 22 - Serbest — Oyun (Motor/Script/Arşiv)
    {
        "Oyun motoru ve betik korumalarını açan araçlar: RenPy (unrpyc/"
        "unrpa), Unity (Il2CppDumper, UnityPy), Unreal (pak/io store), "
        "Godot, RPG Maker, Wwise audio, QuickBMS betikleri, konsol paket "
        "araçları (PS3/PS4 pkg/pfs).",
        "Motorun varlık formatları (assets, pak, rpa) çözümlenir; Il2Cpp "
        "oyunlarında global-metadata.dat ile sembol geri kazanılır, UnityPy "
        "varlıkları Python'da ayıştırır; QuickBMS betikleri yüzlerce oyun "
        "formatını tanır. Script dilleri (RenPy, Lua) decompile edilir.",
        "Unity 5.x–6.x, Unreal Engine 3–5, RenPy 6/7/8, PS3/PS4/PS5 pak "
        "formatları."
    },
    // 23 - Serbest — Diğer
    {
        "Bilinen bir koruyucu markasına oturmayan genel unpacker/extractor/"
        "deobfuscator projeleri: malware unpacker'ları, özel format "
        "çözücüleri, deneysel araştırmalar, retdec gibi genel decompiler "
        "altyapıları ve eğitim amaçlı depolar.",
        "Formatına göre: bellek dump + yapısal analiz, emulator'de "
        "çalıştırma, özel format çözümlemesi veya genel decompiler "
        "çıktılarının temizlenmesi. Bu kategori kataloğun 'serbest "
        "geliştirici' havuzunu oluşturur — yeni ve yükselen teknikler burada "
        "belirir.",
        "Çeşitli — her depo kendi hedef sürümünü açıklar."
    },
};

}  // namespace kb
}  // namespace deep
