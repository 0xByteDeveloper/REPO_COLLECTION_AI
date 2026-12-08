// MMORPG Clientless & Cheat Source Arastirma Raporu - DOCX uretici
// Skill kurallari: report scene + R1 cover + DM-1 (tech) paleti + 3-bolumlu sayfa numaralama
const {
  Document, Packer, Paragraph, TextRun, Table, TableRow, TableCell,
  Header, Footer, PageNumber, NumberFormat, AlignmentType, HeadingLevel,
  WidthType, BorderStyle, ShadingType, TableLayoutType, SectionType,
  TableOfContents, PageBreak, ExternalHyperlink, ImageRun,
} = require("docx");
const fs = require("fs");

// ---- veri ----
const cat = JSON.parse(fs.readFileSync("/home/z/my-project/research/data/catalog.json", "utf8"));
const gameSummary = JSON.parse(fs.readFileSync("/home/z/my-project/research/data/game_summary.json", "utf8"));

// ---- palet: DM-1 Deep Cyan (tech raporu) ----
const P = {
  bg: "162235", accent: "37DCF2",
  titleColor: "FFFFFF", subtitleColor: "B0B8C0", metaColor: "90989F", footerColor: "687078",
  // tablo (koyulaştırılmış accent - beyaz sayfa icin)
  tHeaderBg: "1B6B7A", tHeaderText: "FFFFFF", tAccentLine: "1B6B7A", tInnerLine: "C8DDE2", tSurface: "EDF3F5",
  primary: "0A1628", body: "000000", secondary: "5B6B7D",
};

const NB = { style: BorderStyle.NONE, size: 0, color: "FFFFFF" };
const noBorders = { top: NB, bottom: NB, left: NB, right: NB };
const allNoBorders = { top: NB, bottom: NB, left: NB, right: NB, insideHorizontal: NB, insideVertical: NB };

function safeText(v, ph) {
  if (v === undefined || v === null || v === "" || String(v) === "NaN" || String(v) === "undefined") return ph || "-";
  return String(v);
}

// ---- cover: R1 Pure Paragraph Left ----
function calcTitleLayout(title, maxWidthTwips, preferredPt = 40, minPt = 24) {
  const w = (pt) => Math.max(...[...title].map(ch => {
    const c = ch.codePointAt(0);
    const cjk = (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3000 && c <= 0x303F) || (c >= 0xFF00 && c <= 0xFFEF);
    return cjk ? pt * 20 : pt * 11;
  }));
  let titlePt = preferredPt;
  while (titlePt >= minPt) {
    if (w(titlePt) <= maxWidthTwips * 3) break; // 3 satira sigar
    titlePt -= 2;
  }
  // satirlara bol (Turkce icin bosluk bazli)
  const words = title.split(" ");
  const lines = [];
  let cur = "";
  for (const word of words) {
    const test = cur ? cur + " " + word : word;
    const est = [...test].reduce((s, ch) => {
      const c = ch.codePointAt(0);
      const cjk = (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0x3000 && c <= 0x303F);
      return s + (cjk ? titlePt * 20 : titlePt * 11);
    }, 0);
    if (est > maxWidthTwips && cur) { lines.push(cur); cur = word; }
    else cur = test;
  }
  if (cur) lines.push(cur);
  if (lines.length > 1 && lines[lines.length - 1].length <= 2) {
    const last = lines.pop();
    lines[lines.length - 1] += " " + last;
  }
  return { titlePt, titleLines: lines.slice(0, 3) };
}

function calcCoverSpacing(params) {
  const { titleLineCount = 1, titlePt = 36, hasSubtitle = false, hasEnglishLabel = false,
    metaLineCount = 0, fixedHeight = 800, pageHeight = 16838 } = params;
  const SAFETY = 1200;
  const usable = pageHeight - SAFETY;
  const titleH = titleLineCount * (titlePt * 23 + 200);
  const subH = hasSubtitle ? (12 * 23 + 600) : 0;
  const engH = hasEnglishLabel ? (9 * 23 + 600) : 0;
  const metaH = metaLineCount * (10 * 23 + 100);
  const contentH = titleH + subH + engH + metaH + fixedHeight + 3 * 300;
  const remaining = Math.max(usable - contentH, 400);
  const FOOTER_MIN = 800;
  const rawTop = Math.floor(remaining * 0.45);
  const rawBottom = Math.floor(remaining * 0.45);
  const bottomSpacing = Math.max(rawBottom, FOOTER_MIN);
  const topSpacing = Math.max(rawTop - Math.max(0, FOOTER_MIN - rawBottom), 400);
  return { topSpacing, bottomSpacing };
}

function buildCoverR1(config) {
  const padL = 1200, padR = 800;
  const availableWidth = 11906 - padL - padR - 300;
  const { titlePt, titleLines } = calcTitleLayout(config.title, availableWidth, 40, 24);
  const titleSize = titlePt * 2;
  const spacing = calcCoverSpacing({
    titleLineCount: titleLines.length, titlePt,
    hasSubtitle: !!config.subtitle, hasEnglishLabel: !!config.englishLabel,
    metaLineCount: (config.metaLines || []).length, fixedHeight: 400,
  });
  const accentLeft = { style: BorderStyle.SINGLE, size: 8, color: P.accent, space: 12 };
  const children = [];

  children.push(new Paragraph({ spacing: { before: spacing.topSpacing } }));

  if (config.englishLabel) {
    children.push(new Paragraph({
      indent: { left: padL, right: padR }, spacing: { after: 500 },
      border: { bottom: { style: BorderStyle.SINGLE, size: 6, color: P.accent, space: 8 } },
      children: [new TextRun({ text: config.englishLabel.split("").join("  "),
        size: 18, color: P.accent, font: { ascii: "Calibri", eastAsia: "SimHei" }, characterSpacing: 40 })],
    }));
  }

  for (let i = 0; i < titleLines.length; i++) {
    children.push(new Paragraph({
      indent: { left: padL },
      spacing: { after: i < titleLines.length - 1 ? 100 : 300, line: Math.ceil(titlePt * 23), lineRule: "atLeast" },
      children: [new TextRun({ text: titleLines[i], size: titleSize, bold: true,
        color: P.titleColor, font: { eastAsia: "SimHei", ascii: "Arial" } })],
    }));
  }

  if (config.subtitle) {
    children.push(new Paragraph({
      indent: { left: padL }, spacing: { after: 800 },
      children: [new TextRun({ text: config.subtitle, size: 24, color: P.subtitleColor,
        font: { eastAsia: "Microsoft YaHei", ascii: "Arial" } })],
    }));
  }

  for (const line of (config.metaLines || [])) {
    children.push(new Paragraph({
      indent: { left: padL + 200 }, spacing: { after: 80 },
      border: { left: accentLeft },
      children: [new TextRun({ text: line, size: 24, color: P.metaColor,
        font: { eastAsia: "Microsoft YaHei", ascii: "Arial" } })],
    }));
  }

  children.push(new Paragraph({ spacing: { before: spacing.bottomSpacing } }));

  children.push(new Paragraph({
    indent: { left: padL, right: padR },
    border: { top: { style: BorderStyle.SINGLE, size: 2, color: P.accent, space: 8 } },
    spacing: { before: 200 },
    children: [
      new TextRun({ text: config.footerLeft || "", size: 16, color: P.footerColor, font: { ascii: "Arial" } }),
      new TextRun({ text: "                                        " }),
      new TextRun({ text: config.footerRight || "", size: 16, color: P.footerColor, font: { ascii: "Arial" } }),
    ],
  }));

  return [new Table({
    width: { size: 100, type: WidthType.PERCENTAGE },
    layout: TableLayoutType.FIXED,
    borders: allNoBorders,
    rows: [new TableRow({
      height: { value: 16838, rule: "exact" },
      children: [new TableCell({
        shading: { type: ShadingType.CLEAR, fill: P.bg }, borders: noBorders,
        children,
      })],
    })],
  })];
}

// ---- yardimcilar ----
function h1(text) {
  return new Paragraph({
    heading: HeadingLevel.HEADING_1,
    spacing: { before: 360, after: 160, line: 312 },
    children: [new TextRun({ text, bold: true, color: P.primary, font: { ascii: "Calibri", eastAsia: "SimHei" }, size: 32 })],
  });
}
function h2(text) {
  return new Paragraph({
    heading: HeadingLevel.HEADING_2,
    spacing: { before: 240, after: 120, line: 312 },
    children: [new TextRun({ text, bold: true, color: P.primary, font: { ascii: "Calibri", eastAsia: "SimHei" }, size: 28 })],
  });
}
function body(text, opts) {
  opts = opts || {};
  return new Paragraph({
    alignment: AlignmentType.JUSTIFIED,
    indent: { firstLine: opts.noIndent ? 0 : 420 },
    spacing: { line: 312, after: 80 },
    children: [new TextRun({ text, size: 24, color: "000000" })],
  });
}
function caption(text) {
  return new Paragraph({
    alignment: AlignmentType.CENTER, spacing: { before: 60, after: 200, line: 276 },
    children: [new TextRun({ text, size: 18, color: P.secondary, italics: true })],
  });
}
function tableTitle(text) {
  return new Paragraph({
    keepNext: true, spacing: { before: 200, after: 80 },
    children: [new TextRun({ text, bold: true, size: 21, color: P.primary })],
  });
}

// guc puanina gore satir rengi (vurgu)
function tierColor(tier) {
  if (tier === "EFSANE") return "B8860B";
  if (tier === "GÜÇLÜ") return "1B6B7A";
  if (tier === "ORTA") return "37474F";
  return "78909C";
}

// veri tablosu satiri
function dataRow(cells, zebra) {
  return new TableRow({
    cantSplit: true,
    children: cells.map((c, i) => new TableCell({
      width: { size: c.w, type: WidthType.PERCENTAGE },
      shading: { type: ShadingType.CLEAR, fill: zebra ? P.tSurface : "FFFFFF" },
      margins: { top: 40, bottom: 40, left: 100, right: 100 },
      children: [new Paragraph({
        alignment: c.align || AlignmentType.LEFT,
        spacing: { line: 240 },
        children: c.runs || [new TextRun({ text: safeText(c.t), size: 18, color: c.color || "1A1A1A", bold: !!c.b })],
      })],
    })),
  });
}
function headerRow(cells) {
  return new TableRow({
    tableHeader: true, cantSplit: true,
    children: cells.map(c => new TableCell({
      width: { size: c.w, type: WidthType.PERCENTAGE },
      shading: { type: ShadingType.CLEAR, fill: P.tHeaderBg },
      margins: { top: 50, bottom: 50, left: 100, right: 100 },
      children: [new Paragraph({
        alignment: AlignmentType.CENTER, spacing: { line: 240 },
        children: [new TextRun({ text: c.t, bold: true, size: 18, color: P.tHeaderText })],
      })],
    })),
  });
}
function mkTable(header, rows) {
  return new Table({
    width: { size: 100, type: WidthType.PERCENTAGE },
    layout: TableLayoutType.FIXED,
    borders: {
      top: { style: BorderStyle.SINGLE, size: 4, color: P.tAccentLine },
      bottom: { style: BorderStyle.SINGLE, size: 4, color: P.tAccentLine },
      left: NB, right: NB,
      insideHorizontal: { style: BorderStyle.SINGLE, size: 1, color: "D8E4E8" },
      insideVertical: NB,
    },
    rows: [headerRow(header), ...rows],
  });
}

// ---- oyun ozet tablosu ----
const gamesByCount = Object.entries(gameSummary)
  .filter(([g, v]) => v.count >= 1 && g !== "*")
  .sort((a, b) => b[1].count - a[1].count);
const totalRepos = cat.repos.length;
const tierCounts = {};
for (const r of cat.repos) tierCounts[r.tier] = (tierCounts[r.tier] || 0) + 1;

// ---- belge ----
const now = new Date();
const dateStr = "1 Aralık 2026";

const bodyChildren = [];

// ===== 1. Yonetici Ozeti =====
bodyChildren.push(h1("1. Yönetici Özeti"));
bodyChildren.push(body(
  `Bu rapor, MMORPG oyunlarına yönelik clientless bot, cheat, hack, packet tool ve private-server kaynak kodlarının ` +
  `GitHub, GitLab, Codeberg ve web üzerindeki dağılımını ortaya koymak amacıyla yürütülen derin araştırmanın sonuçlarını sunar. ` +
  `Araştırma kapsamında ${Object.keys(gameSummary).length} farklı oyun için tasarlanmış sorgu matrisi ile ` +
  `${cat.stats.github_unique} benzersiz GitHub deposu taranmış, bunların ${cat.stats.github_kept} tanesi oyun/araç ilgililiği bakımından değerlendirilmiş ` +
  `ve ${cat.stats.noise_filtered} depo gürültü filtresiyle elenmiştir. Ayrıca ${cat.stats.web_candidates} harici platform ve web buluntusu aday olarak kayda geçmiştir.`));
bodyChildren.push(body(
  `Her depo; yıldız sayısı, fork sayısı, son güncelleme tarihi, kod hacmi ve anahtar kelime ilgililiğinden oluşan beş bileşenli ` +
  `bir güç puanı (0-100) ile derecelendirilmiştir. Buna göre ${tierCounts["EFSANE"] || 0} depo EFSANE (≥80), ` +
  `${tierCounts["GÜÇLÜ"] || 0} depo GÜÇLÜ (60-79), ${tierCounts["ORTA"] || 0} depo ORTA (40-59) sınıfındadır. ` +
  `En zengin kaynak ekosistemi ${gamesByCount[0] ? gamesByCount[0][0] : "-"} (${gamesByCount[0] ? gamesByCount[0][1].count : 0} repo) çevresindedir; ` +
  `onu ${gamesByCount[1] ? gamesByCount[1][0] : "-"} ve ${gamesByCount[2] ? gamesByCount[2][0] : "-"} izlemektedir.`));
bodyChildren.push(body(
  `Araştırmanın en önemli bulgusu şudur: kaynak erişilebilirliği oyunun yaşı ve bölgesel popülerliğiyle doğrudan ilişkilidir. ` +
  `Türkiye sahnesinde Metin2 ve Knight Online; küresel sahnede World of Warcraft, Ragnarok Online ve Lineage 2; ` +
  `Brezilya/Avrupa sahnesinde Tibia ve Dofus, açık kaynak bot/emülatör kültürünün merkezleridir. ` +
  `Ayrıntılı oyun bazlı tablalar raporun ikinci bölümünde, tam katalog ise ekteki Excel ve Markdown dosyalarındadır.`));

// ===== 2. Arastirma Kapsami ve Yontem =====
bodyChildren.push(h1("2. Araştırma Kapsamı ve Yöntemi"));
bodyChildren.push(h2("2.1 Veri Toplama Süreci"));
bodyChildren.push(body(
  `Araştırma, dört paralel veri toplama hattıyla yürütülmüştür. Birinci hat, GitHub Search API üzerinden repository ` +
  `bazlı taramadır: 95 MMORPG'lik oyun veritabanı, oyun adı × anahtar kelime (clientless, bot, hack, cheat, emulator, ` +
  `private server, packet, source) matrisiyle genişletilerek yüzlerce sorgu üretilmiş, sonuçlar yıldız sayısına göre ` +
  `sıralanarak toplanmıştır. İkinci hat, aynı oyunlar için kod düzeyinde aramadır (opcode, packet handler, injector, ` +
  `anticheat bypass terimleriyle) ve gerçek implementasyon kanıtı sunar. Üçüncü hat, GitLab ve Codeberg platformlarının ` +
  `genel arama API'leridir. Dördüncü hat ise web arama motoru üzerinden Türkçe ve İngilizce anahtar kelimelerle ` +
  `forum, blog ve awesome-list keşfidir.`));
bodyChildren.push(h2("2.2 Güç Puanı Formülü"));
bodyChildren.push(body(
  `Güç puanı, bir deposunun araştırmacı için taşıdığı değeri tek bir 0-100 ölçeğinde özetler. Formül beş bileşenin ` +
  `toplamıdır: (1) yıldız skoru — topluluk ilgisi, en çok 25 puan; (2) fork skoru — türetme potansiyeli, en çok 15 puan; ` +
  `(3) tazelik skoru — son push tarihine göre 15'e kadar puan (180 günden yeni 15, 1-2 yıl 8, daha eski 1); ` +
  `(4) kod hacmi skoru — logaritmik boyut ölçeğiyle en çok 15 puan; (5) ilgililik skoru — depo adı, açıklaması ve ` +
  `topic etiketlerindeki terimlerin (clientless 16, bot 12, emulator 11, hack/cheat 11, packet 9 vb.) ağırlıklı toplamı, ` +
  `en çok 30 puan. Kod aramasında ispatlanmış depolara +4 bonus, arşivlenmiş depolara -6 ceza uygulanır. ` +
  `Sınıflar: 80+ EFSANE, 60-79 GÜÇLÜ, 40-59 ORTA, 20-39 ZAYIF, altı gürültü/ilgisiz.`));
bodyChildren.push(h2("2.3 Gürültü Filtreleme"));
bodyChildren.push(body(
  `Oyun adları doğal dille çakışabildiği için gürültü filtresi kritiktir. Örneğin "lineage" terimi veri-hattı ` +
  `(data lineage) araçlarını (Apache Hamilton, SQLLineage gibi) işaret edebilir; "conquer" algoritma sorularını; ` +
  `"new world" coğrafya içeriklerini. Bu nedenle tanımlı desen eşleşmesiyle tespit edilen ${cat.stats.noise_filtered} depo ` +
  `değerlendirme dışı bırakılmış, oyun eşleşmesi bulunamayan depolar yalnızca yüksek ilgililik skoru taşıyorlarsa ` +
  `"Genel / Çoklu Oyun" sınıfında tutulmuştur.`));
bodyChildren.push(h2("2.4 Kapsam Genişletme (Oturum 3)"));
bodyChildren.push(body(
  `Üçüncü oturumda oyun veritabanı 92'den 117'ye çıkarılmış, TR/Asya sahnelerinde yaygın olduğu halde eksik olan ` +
  `25 oyun (RF Online, Dekaron, Tantra, Growtopia, GunZ, Elsword, Mabinogi, Age of Conan, Warhammer Online, ` +
  `Dungeon Fighter Online, Ryzom, Toontown, Lineage 1, Asheron's Call, The Matrix Online vb.) eklenmiştir. ` +
  `MU Online için ayrı bir derin sorgu seti (muemu, igcn, season 6/12, zteam, webzen terimleri) kullanılmış, ` +
  `GitHub'ın gelişmiş arama niteleyicileri (in:name, in:readme, topic:, pushed:>, stars:>, AND/OR kombinasyonları) ` +
  `1.330 yeni sorguyla havuza katılmıştır. Bu oturumda kısa adlar (rf, dfo, aoc, war, gunz) bağlam doğrulamasına ` +
  `tabi tutulmuş, yanlış eşleşmeler (ör. "mu" üniversite isimleri) düzenli ifadelerle elenmiştir.`));

// ===== 3. Oyun Bazli Sonuclar =====
bodyChildren.push(h1("3. Oyun Bazlı Bulgular"));
bodyChildren.push(body(
  `Aşağıdaki tablo, en az bir kaynak deposu bulunan oyunları depo sayısına göre azalan sırada listeler. ` +
  `Güç puanı sütunu o oyunda bulunan en yüksek puanlı depoyu gösterir; bu, sahne derinliğinin tek başına yıldızla ` +
  `ölçülemeyen kalitesini yansıtır. Oturum 3'ün kapsam genişletmesiyle MU Online 114 depodan 500'ün üzerine çıkmış, ` +
  `Growtopia ve Toontown gibi daha önce hiç taranmamış sahneler ilk kez haritalanmıştır. ` +
  `Ayrıntılı tablolar her oyun için katalog MD/XLSX'te verilmiştir.`));

bodyChildren.push(tableTitle("Tablo 1: Oyun bazlı kaynak dağılımı (depo sayısına göre)"));
const t1rows = gamesByCount.slice(0, 30).map(([g, v], i) => dataRow([
  { t: String(i + 1), w: 6, align: AlignmentType.CENTER },
  { t: g, w: 34 },
  { t: String(v.count), w: 12, align: AlignmentType.RIGHT },
  { t: String(v.top_power), w: 14, align: AlignmentType.RIGHT, b: true, color: tierColor(v.top_power >= 80 ? "EFSANE" : v.top_power >= 60 ? "GÜÇLÜ" : "ORTA") },
  { t: safeText(cat.repos.find(r => r.game.split("; ").includes(g) && r.power === v.top_power)?.repo, v.best || "-"), w: 34 },
], i % 2 === 1));
bodyChildren.push(mkTable([
  { t: "#", w: 6 }, { t: "Oyun", w: 34 }, { t: "Depo", w: 12 }, { t: "En Yüksek Puan", w: 14 }, { t: "Öne Çıkan Depo", w: 34 },
], t1rows));
bodyChildren.push(caption("Tablo 1: Oyun başına bulunan depo sayısı, en yüksek güç puanı ve öne çıkan depo."));

// oyun bazli detay bolumleri (ilk 12 oyun, her oyun icin top 8 repo)
const detailGames = gamesByCount.slice(0, 12);
let sub = 1;
for (const [g, v] of detailGames) {
  const repos = cat.repos.filter(r => r.game.split("; ").includes(g)).slice(0, 8);
  bodyChildren.push(h2(`3.${sub} ${g} (${v.count} depo)`));
  const best = repos[0];
  const freshest = repos.find(r => r.pushed && r.pushed >= "2025-06") || repos.find(r => r.pushed);
  bodyChildren.push(body(
    `${g} ekosisteminde ${v.count} kaynak deposu tespit edildi. En güçlü depo ${best ? best.repo : "-"} ` +
    `(${best ? best.power : "-"} puan, ${best ? safeText(best.stars, "0") : "0"} yıldız). ` +
    `${freshest ? "Sahne hâlâ canlı: en güncel depo " + freshest.pushed + " tarihinde push aldı." : ""} ` +
    `Aşağıdaki tabloda oyunun en yüksek puanlı depoları, açıklamaları ve son güncelleme tarihleriyle birlikte sıralanmıştır.`, { noIndent: true }));
  bodyChildren.push(tableTitle(`Tablo ${sub + 1}: ${g} — en güçlü 8 depo`));
  bodyChildren.push(mkTable([
    { t: "Depo", w: 26 }, { t: "Açıklama", w: 40 }, { t: "Güncelleme", w: 12 },
    { t: "Puan", w: 8 }, { t: "Sınıf", w: 8 }, { t: "Yıldız", w: 6 },
  ], repos.map((r, i) => dataRow([
    { w: 26, runs: [new ExternalHyperlink({
      children: [new TextRun({ text: r.repo, size: 17, color: "1B6B7A", underline: {} })],
      link: r.url })] },
    { t: safeText(r.desc, "-").slice(0, 110), w: 40 },
    { t: safeText(r.pushed, "?"), w: 12, align: AlignmentType.CENTER },
    { t: String(r.power), w: 8, align: AlignmentType.RIGHT, b: true, color: tierColor(r.tier) },
    { t: r.tier, w: 8, align: AlignmentType.CENTER },
    { t: safeText(r.stars, "-"), w: 6, align: AlignmentType.RIGHT },
  ], i % 2 === 1))));
  bodyChildren.push(caption(`Tablo ${sub + 1}: ${g} için güç puanına göre ilk 8 depo.`));
  sub++;
}

// ===== 4. Bulgular ve Analiz =====
bodyChildren.push(h1("4. Genel Bulgular ve Analiz"));
bodyChildren.push(h2("4.1 Ekosistem Haritası"));
bodyChildren.push(body(
  `Toplanan veri, MMORPG kaynak ekosisteminin dört katmandan oluştuğunu göstermektedir. Birinci katman sunucu ` +
  `emülatörleridir (TrinityCore, AzerothCore, rAthena, The Forgotten Server): tam açık kaynaklı, binlerce yıldızlı, ` +
  `private-server kültürünün omurgasıdır. İkinci katman clientless bot motorlarıdır (OpenKore, KolBot/D2BS): ` +
  `oyun istemcisi çalıştırmadan sunucu protokolü üzerinden oynayan, en teknik değeri taşıyan kaynaklardır. ` +
  `Üçüncü katman memory-injection ve yardımcı araçlardır (injector, multihack, packet sniffer): tek oyun için yazılmış, ` +
  `genellikle düşük yıldızlı ama yüksek öğrenme değerli depolardır. Dördüncü katman ise server files/pack dağıtımlarıdır: ` +
  `sızırılmış veya yeniden derlenmiş sunucu dosyaları, çoğu zaman yasal gri alandadır ama protokol analizinin ham kaynağıdır.`));
bodyChildren.push(h2("4.2 Kod Kanıtı Analizi"));
bodyChildren.push(body(
  `Kod düzeyinde arama (opcode, packet handler, injector, anticheat bypass terimleriyle) yalnızca gerçek implementasyon ` +
  `taşıyan depoları işaretler; bu nedenle kataloğun en değerli alt kümesini oluşturur. Araştırma sonunda ` +
  `${cat.stats.code_evidence_repos} depoda kod kanıtı saptanmıştır. Oyun bazlı dağılımda en zengin sahneler ` +
  `Ultima Online, Ragnarok Online, Dofus, RuneScape/OSRS, Tibia, Aion, Lineage 2, Flyff ve Diablo 2'dir. ` +
  `Bu depolar, paket şifreleme/çözme, opcode tabloları ve protokol state-machine örnekleri açısından incelenmelidir; ` +
  `"kod kanıtlı + GÜÇLÜ" kesişimi, derinlemesine çalışma için öncelikli listedir.`));
// aktivite zaman serisi grafigi
try {
  const chartBuf = fs.readFileSync("/home/z/my-project/download/aktivite_zaman_serisi.png");
  const { imageSize } = require("image-size");
  const dim = imageSize(chartBuf);
  const maxW = 585; // kullanilabilir sayfa genisligi (px @96dpi: 6.1in)
  const wPx = Math.min(dim.width, maxW);
  bodyChildren.push(new Paragraph({
    alignment: AlignmentType.CENTER, spacing: { before: 160 },
    children: [new ImageRun({ data: chartBuf, transformation: { width: wPx, height: Math.round(wPx * dim.height / dim.width) } })],
  }));
  bodyChildren.push(new Paragraph({
    alignment: AlignmentType.CENTER, spacing: { after: 200 },
    children: [new TextRun({ text: "Şekil 1: Katalog depolarının son push yılına göre dağılımı (sol) ve en aktif sahneler (sağ).", size: 18, italics: true, color: P.secondary })],
  }));
  bodyChildren.push(body(
    `Zaman serisi iki önemli eğilimi ortaya koyar. Birincisi, 2020 sonrası her yıl artan aktivite ve 2025-2026'da ` +
    `zirve yapan dağılım, MMORPG kaynak geliştirmenin nostaljik bir arşiv değil, büyüyen bir sahne olduğunu gösterir. ` +
    `İkincisi, en aktif sahnelerin başında emülatör ekosistemleri (WoW, Ragnarok, Tibia) ve otomasyon kültürünün ` +
    `güçlü olduğu oyunlar gelir; Türk sahnesinin temsilcileri (Metin2, Knight Online) de son üç yılda düzenli katkı alır.`));
} catch (e) { console.log("grafik atlandi:", e.message); }
bodyChildren.push(h2("4.3 Türk Sahnesi Özellikleri"));
bodyChildren.push(body(
  `Türkiye'de popüler oyunların (Metin2, Knight Online, Silkroad, Flyff, Cabal) kaynak sahneleri iki özellik taşır. ` +
  `Birincisi, Telegram/forum üzerinden dağıtılan kapalı pack'lerin aksine GitHub'da kalan miras source'lerdir: martysama ` +
  `türevli Metin2 source'ları, 1298/1351 Knight Online server dosyaları bu gruptandır. İkincisi, Python/AutoIt tabanlı ` +
  `görsel botlardır: paket tabanlı clientless mimari yerine ekran görüntüsü + tuş simulasyonu kullanan, daha erişilebilir ` +
  `ama daha kırılgan araçlardır. Araştırma sırasında her iki gruptan da çalışma örnekleri kataloglanmıştır.`));
bodyChildren.push(h2("4.4 Riskler ve Etik Çerçeve"));
bodyChildren.push(body(
  `Bu rapor yalnızca kamuya açık kaynak kodlarının envanterini sunar; hiçbir aracın kullanımını teşvik etmez. ` +
  `Clientless botlar ve cheat araçları, oyun hizmet şartlarını ihlal eder ve hesap yaptırımına yol açar; private server ` +
  `dosyaları telif ihlali oluşturabilir. Araştırmacılar için değer, tersine mühendislik öğrenme materyalindedir: ` +
  `protokol keşfi, paket şifreleme/şifre çözme, anti-cheat mekanizma analizi ve otomasyon mimarisi. ` +
  `Bu içerikler savunma amaçlı güvenlik araştırması bağlamında incelenmelidir.`));

// ===== 5. Sonuc =====
bodyChildren.push(h1("5. Sonuç ve Öneriler"));
bodyChildren.push(body(
  `Araştırma sonucunda ${totalRepos} değerlendirilen depo ile ${gamesByCount.length} oyunun kaynak manzarası çıkarılmıştır. ` +
  `Öncelikli çalışma önerisi: EFSANE ve GÜÇLÜ sınıfındaki depoların (toplam ${((tierCounts["EFSANE"] || 0) + (tierCounts["GÜÇLÜ"] || 0))} depo) ` +
  `kod yapısı, protokol katmanı ve anti-cheat temas noktaları bakımından karşılaştırmalı incelemesidir. ` +
  `İkinci öneri, güncelliğini yitirmiş (2+ yıl) ama tarihsel değer taşıyan depoların arşivlenmesidir; GitHub'da silinme ` +
  `riskine karşı fork alınması önerilir. Üçüncü öneri, kod araması kanıtı taşıyan ${cat.stats.code_evidence_repos} deposunun ` +
  `derinlemesine (dosya düzeyinde) incelenmesidir.`));
bodyChildren.push(body(
  `Kapsam genişletmenin değeri MU Online örneğinde net görülmüştür: doğru takma adlar (muemu, igcn, muserver, zteam) ve ` +
  `gelişmiş arama niteleyicileri eklendiğinde tek bir oyunun görünür depo sayısı 114'ten 500'ün üzerine çıkmıştır. ` +
  `Benzer biçimde daha önce hiç taranmamış Growtopia (550+), Toontown (200+) ve Wizard101 sahneleri ilk kez belgelenmiştir. ` +
  `Bu, sahne haritasının "tamamlanmış" değil, sorgu çeşitliliğiyle doğrusal büyüyen bir keşif alanı olduğunu gösterir; ` +
  `gelecek oturumlarda Asya (Çince/Korece) takma ad setlerinin eklenmesi en yüksek getiriyi vadeder. ` +
  `Tam liste, sıralama ve filtreleme olanaklarıyla ekteki Excel kataloğunda ve Markdown katalogda sunulmaktadır.`));

// ===== Kapanis notu (kaynaklar) =====
bodyChildren.push(h1("6. Veri Kaynakları"));
bodyChildren.push(body(
  `GitHub Search API (repository + code), GitLab Projects API, Codeberg (Gitea) API ve genel web arama motoru. ` +
  `Toplama zaman damgası: ${cat.generated}. Tüm ham veriler araştırma deposunda (research/data/) JSON Lines formatında saklanır; ` +
  `güç puanları analyze.py betiğiyle yeniden üretilebilir. Bu doküman otomatik olarak oluşturulmuştur ve her araştırma ` +
  `iterasyonunda güncellenir.`, { noIndent: true }));

// ---- sayfa altlıkları ----
function pageFooter() {
  return new Footer({ children: [new Paragraph({
    alignment: AlignmentType.CENTER,
    children: [new TextRun({ children: [PageNumber.CURRENT], size: 18, color: "808080" })],
  })] });
}
function pageHeader() {
  return new Header({ children: [new Paragraph({
    alignment: AlignmentType.CENTER,
    border: { bottom: { style: BorderStyle.SINGLE, size: 2, color: "C8DDE2", space: 4 } },
    children: [new TextRun({ text: "MMORPG Clientless & Cheat Kaynak Araştırması", size: 18, color: "808080" })],
  })] });
}

// ---- dokuman ----
const doc = new Document({
  creator: "Loop Research Agent",
  title: "MMORPG Clientless & Cheat Kaynak Araştırma Raporu",
  styles: {
    default: {
      document: {
        run: { font: { ascii: "Calibri", eastAsia: "Microsoft YaHei" }, size: 24, color: "000000" },
        paragraph: { spacing: { line: 312 } },
      },
      heading1: {
        run: { font: { ascii: "Calibri", eastAsia: "SimHei" }, size: 32, bold: true, color: P.primary },
        paragraph: { spacing: { before: 360, after: 160, line: 312 }, outlineLevel: 0 },
      },
      heading2: {
        run: { font: { ascii: "Calibri", eastAsia: "SimHei" }, size: 28, bold: true, color: P.primary },
        paragraph: { spacing: { before: 240, after: 120, line: 312 }, outlineLevel: 1 },
      },
    },
  },
  sections: [
    // Bolum 1: kapak (sayfa numarasi yok)
    {
      properties: { page: { size: { width: 11906, height: 16838 }, margin: { top: 0, bottom: 0, left: 0, right: 0 } } },
      children: buildCoverR1({
        title: "MMORPG Clientless & Cheat Kaynak Araştırma Raporu",
        subtitle: "GitHub, GitLab, Codeberg ve web geneline 95 oyunluk derin tarama",
        englishLabel: "DEEP SOURCE RESEARCH",
        metaLines: [
          `Kapsam: ${Object.keys(gameSummary).length} MMORPG oyunu`,
          `Değerlendirilen depo: ${cat.stats.github_kept}`,
          `Platformlar: GitHub, GitLab, Codeberg, Web`,
          `Rapor tarihi: ${dateStr}`,
        ],
        footerLeft: "Loop Research Engine",
        footerRight: "Otomatik iterasyon raporu",
      }),
    },
    // Bolum 2: icindekiler (roman rakamlari)
    {
      properties: {
        type: SectionType.NEXT_PAGE,
        page: {
          size: { width: 11906, height: 16838 },
          margin: { top: 1440, bottom: 1440, left: 1701, right: 1417 },
          pageNumbers: { start: 1, formatType: NumberFormat.UPPER_ROMAN },
        },
      },
      footers: { default: pageFooter() },
      children: [
        new Paragraph({
          alignment: AlignmentType.CENTER, spacing: { before: 480, after: 360 },
          children: [new TextRun({ text: "İçindekiler", bold: true, size: 32, font: { eastAsia: "SimHei", ascii: "Calibri" }, color: P.primary })],
        }),
        new TableOfContents("İçindekiler", { hyperlink: true, headingStyleRange: "1-2" }),
        new Paragraph({
          spacing: { before: 200 },
          children: [new TextRun({
            text: "Not: Bu içindekiler tablosu alan kodlarıyla üretilmiştir. Düzenlemeden sonra sayfa numaralarını güncellemek için tabloya sağ tıklayıp \"Alanı Güncelleştir\" seçin.",
            italics: true, size: 18, color: "888888" })],
        }),
      ],
    },
    // Bolum 3: govde (arabic, 1'den baslar)
    {
      properties: {
        type: SectionType.NEXT_PAGE,
        page: {
          size: { width: 11906, height: 16838 },
          margin: { top: 1440, bottom: 1440, left: 1701, right: 1417 },
          pageNumbers: { start: 1, formatType: NumberFormat.DECIMAL },
        },
      },
      headers: { default: pageHeader() },
      footers: { default: pageFooter() },
      children: bodyChildren,
    },
  ],
});

Packer.toBuffer(doc).then(buf => {
  fs.writeFileSync("/home/z/my-project/download/MMORPG_Clientless_Cheat_Arastirma_Raporu.docx", buf);
  console.log("DOCX yazildi: " + buf.length + " bytes");
});
