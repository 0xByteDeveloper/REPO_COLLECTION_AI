// web_data.cpp — OTOMATİK ÜRETİLDİ (tools/embed_web.py). DÜZENLEMEYE GEREK YOK
// web/panel.html gömülü kopyası — ikili tek başına UI'ı taşır (x10 UI)
#include "iz.hpp"

namespace iz {
namespace data {

const char* EMBEDDED_PANEL_HTML() {
    static const char PANEL[] = R"izweb10raw(
<!doctype html>
<html lang="tr">
<head>
<meta charset="utf-8">
<title>izleyiciFinder — Kan Emici Tarayıcı · Kapatan · Canlı İzleme · Geniş Optimizer · Performans Ölçer</title>
<style>
  :root{
    --bg:#0a0e14; --panel:#0d1117; --card:#11161d; --line:#30363d;
    --red:#f85149; --amber:#d29922; --blue:#58a6ff; --green:#3fb950;
    --txt:#e6edf3; --mut:#8b949e; --mono:Consolas,Menlo,monospace;
  }
  *{box-sizing:border-box}
  body{font-family:"Segoe UI",system-ui,sans-serif;background:var(--bg);color:var(--txt);margin:0;padding:0}
  header{padding:14px 22px 10px;border-bottom:1px solid var(--line);background:linear-gradient(180deg,#0d1117,#0a0e14);display:flex;align-items:center;gap:12px;flex-wrap:wrap}
  h1{font-size:20px;margin:0;color:#fff;letter-spacing:.5px}
  h1 b{color:var(--red)}
  .badge{border:1px solid var(--line);border-radius:14px;padding:2px 10px;font-size:11px;color:var(--mut)}
  .badge.mod{color:var(--blue);border-color:#1f3a5f}
  .badge.admin{color:var(--amber);border-color:#4a3a12}
  #skorchip{margin-left:auto;border:1px solid var(--line);border-radius:10px;padding:6px 14px;text-align:center}
  #skorchip b{font-size:22px;display:block}
  #skorchip.dusuk b{color:var(--red)} #skorchip.orta b{color:var(--amber)} #skorchip.yuksek b{color:var(--green)}
  nav{display:flex;gap:4px;padding:10px 22px 0;border-bottom:1px solid var(--line);background:var(--panel)}
  nav button{background:none;border:1px solid transparent;border-bottom:2px solid transparent;color:var(--mut);
    font-size:14px;font-weight:600;padding:10px 18px;cursor:pointer}
  nav button .num{display:inline-block;background:var(--red);color:#fff;border-radius:6px;font-size:12px;padding:1px 7px;margin-right:7px}
  nav button.on{color:#fff;border-bottom-color:var(--red)}
  nav button:hover{color:var(--txt)}
  main{padding:18px 22px;max-width:1280px;margin:0 auto}
  section.modul{display:none} section.modul.on{display:block}
  .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:10px;margin:14px 0}
  .stat{border:1px solid var(--line);border-radius:10px;padding:12px;text-align:center;background:var(--card)}
  .stat span{color:var(--mut);font-size:12px}
  .stat b{display:block;font-size:30px;margin-top:3px}
  .kan b{color:var(--red)} .sup b{color:var(--amber)} .bil b{color:var(--blue)} .tem b{color:var(--green)}
  .stat .bar{height:8px;background:#21262d;border-radius:6px;overflow:hidden;margin-top:8px}
  .stat .bar>i{display:block;height:100%;width:0;background:linear-gradient(90deg,var(--red),var(--amber),var(--green));transition:width .6s}
  button.ana{background:linear-gradient(180deg,#b62324,#8e1c1d);color:#fff;border:1px solid #f8514988;border-radius:10px;
    font-size:15px;font-weight:700;padding:12px 26px;cursor:pointer}
  button.ana:disabled{opacity:.5;cursor:wait}
  button.ikincil{background:#21262d;color:var(--txt);border:1px solid var(--line);border-radius:8px;padding:8px 16px;cursor:pointer;font-size:13px}
  button.ikincil:hover{border-color:#8b949e}
  .kattr{display:grid;grid-template-columns:repeat(auto-fill,minmax(168px,1fr));gap:8px;margin:12px 0}
  .kat{border:1px solid var(--line);border-radius:9px;padding:10px 12px;background:var(--card);cursor:pointer;position:relative}
  .kat:hover{border-color:#58a6ff66}
  .kat.on{border-color:var(--blue);box-shadow:0 0 0 1px #58a6ff33 inset}
  .kat .ad{font-size:13px;font-weight:600}
  .kat .sayi{font-size:22px;font-weight:800;color:var(--red)}
  .kat .toplam{font-size:11px;color:var(--mut)}
  .kat .isaret{position:absolute;top:8px;right:10px;color:var(--green);font-weight:800;display:none}
  .kat.on .isaret{display:block}
  table{border-collapse:collapse;width:100%;font-size:13px}
  th,td{border-bottom:1px solid #21262d;padding:7px 10px;text-align:left;vertical-align:top}
  th{color:var(--mut);font-size:11px;text-transform:uppercase;letter-spacing:.5px}
  .hukum{font-weight:800;white-space:nowrap}
  .hukum.kan{color:var(--red)} .hukum.sup{color:var(--amber)} .hukum.bil{color:var(--blue)} .hukum.tem{color:var(--green)}
  .kart{border:1px solid var(--line);border-left-width:4px;border-radius:8px;padding:10px 14px;margin:8px 0;background:var(--card)}
  .kart.kan{border-left-color:var(--red)} .kart.sup{border-left-color:var(--amber)}
  .kart.bil{border-left-color:var(--blue)} .kart.tem{border-left-color:var(--green)}
  .kart h3{margin:0 0 4px;font-size:14px}
  code{background:#161b22;padding:1px 6px;border-radius:4px;color:#7ee787;font-family:var(--mono);font-size:12px;word-break:break-all}
  .muted{color:var(--mut)} .kucuk{font-size:12px}
  .satir{display:flex;gap:10px;align-items:center;flex-wrap:wrap;margin:12px 0}
  .satir input[type=text]{background:#161b22;border:1px solid var(--line);border-radius:8px;color:var(--txt);
    padding:9px 12px;font-size:13px;font-family:var(--mono);flex:1;min-width:260px}
  .satir select{background:#161b22;border:1px solid var(--line);border-radius:8px;color:var(--txt);padding:9px;font-size:13px}
  .durumsatiri{font-size:13px;color:var(--mut);margin:6px 0;min-height:18px}
  .durumsatiri b{color:var(--green)}
  .panelkutu{border:1px solid var(--line);border-radius:10px;background:var(--panel);padding:14px 16px;margin:14px 0}
  .panelkutu>h2{margin:0 0 4px;font-size:15px;color:#fff}
  .sayfalama{display:flex;gap:6px;align-items:center;margin:10px 0;font-size:13px;color:var(--mut)}
  .sayfalama button{background:#21262d;border:1px solid var(--line);color:var(--txt);border-radius:6px;padding:4px 12px;cursor:pointer}
  .sayfalama input{width:90px;background:#161b22;border:1px solid var(--line);color:var(--txt);border-radius:6px;padding:4px 8px;text-align:center}
  .cips{display:flex;gap:6px;flex-wrap:wrap;margin:8px 0}
  .cips button{background:#21262d;color:var(--txt);border:1px solid var(--line);border-radius:16px;padding:5px 14px;font-size:12px;cursor:pointer}
  .cips button.on{background:#1f6feb;border-color:#1f6feb;color:#fff}
  .secimbar{position:sticky;bottom:0;background:#0d1117ee;border:1px solid var(--line);border-radius:10px;
    padding:10px 16px;display:flex;gap:14px;align-items:center;flex-wrap:wrap;margin-top:14px;backdrop-filter:blur(4px)}
  .secimbar .bilgi{color:var(--mut);font-size:13px}
  .feed{max-height:520px;overflow-y:auto;border:1px solid var(--line);border-radius:10px;padding:8px;background:#0b0f14}
  .olay{border:1px solid var(--line);border-left-width:4px;border-radius:8px;padding:8px 12px;margin:6px 0;background:var(--card)}
  .olay.kan{border-left-color:var(--red)} .olay.sup{border-left-color:var(--amber)} .olay.bil{border-left-color:var(--blue)}
  .olay .zaman{color:var(--mut);font-family:var(--mono);font-size:11px}
  .olay .ust{display:flex;gap:8px;align-items:baseline;flex-wrap:wrap}
  .olay .tur{font-size:10px;font-weight:800;border-radius:4px;padding:1px 7px;background:#21262d;border:1px solid var(--line)}
  .olay.kan .tur{color:var(--red);border-color:#f8514955} .olay.sup .tur{color:var(--amber);border-color:#d2992255}
  .olay .hedef{font-family:var(--mono);font-size:12px;color:#7ee787}
  .olay .aksiyon{color:var(--green);font-size:12px;font-weight:700}
  .anahtar{display:flex;align-items:center;gap:8px;cursor:pointer;font-size:13px;color:var(--mut)}
  .anahtar .top{width:38px;height:20px;background:#21262d;border-radius:10px;position:relative;border:1px solid var(--line)}
  .anahtar .top::after{content:'';position:absolute;top:1px;left:1px;width:16px;height:16px;border-radius:50%;background:var(--mut);transition:.2s}
  .anahtar.on .top{background:#5c1d1f;border-color:var(--red)}
  .anahtar.on .top::after{left:19px;background:var(--red)}
  .anahtar.on{color:var(--red);font-weight:700}
  /* ---- 4 · GENİŞ OPTİMIZER (winutil tarzı geniş menü) ---- */
  .optcips{display:flex;gap:6px;flex-wrap:wrap;margin:10px 0}
  .optcips button{background:#21262d;color:var(--txt);border:1px solid var(--line);border-radius:16px;
    padding:5px 13px;font-size:12px;cursor:pointer;font-weight:600}
  .optcips button.on{background:#1f6feb;border-color:#1f6feb;color:#fff}
  .optcips button .s{color:var(--mut);font-weight:400;margin-left:5px}
  .optcips button.on .s{color:#cfe3ff}
  .optgrid{display:grid;grid-template-columns:repeat(auto-fill,minmax(360px,1fr));gap:8px;margin:10px 0;
    max-height:620px;overflow-y:auto;padding:2px}
  .optkutu{border:1px solid var(--line);border-radius:9px;padding:9px 11px;background:var(--card);
    cursor:pointer;position:relative;transition:border-color .15s}
  .optkutu:hover{border-color:#58a6ff66}
  .optkutu.on{border-color:var(--red);box-shadow:0 0 0 1px #f8514933 inset}
  .optkutu .ust{display:flex;gap:8px;align-items:flex-start}
  .optkutu input[type=checkbox]{margin-top:3px;flex:none}
  .optkutu .ad{font-size:13px;font-weight:700;line-height:1.35}
  .optkutu .acik{font-size:11.5px;color:var(--mut);line-height:1.45;margin-top:4px}
  .optkutu .alt{display:flex;gap:5px;flex-wrap:wrap;margin-top:7px;align-items:center}
  .optrozet{font-size:10px;font-weight:800;border-radius:4px;padding:1px 7px;border:1px solid var(--line);background:#21262d;color:var(--mut)}
  .optrozet.oneri{color:#7ee787;border-color:#1f4d2a}
  .optrozet.risk-orta{color:var(--amber);border-color:#4a3a12}
  .optrozet.risk-yuksek{color:var(--red);border-color:#5c1d1f}
  .optrozet.dur-uygulanmis{color:var(--green);border-color:#1f4d2a}
  .optrozet.dur-acik{color:var(--red);border-color:#5c1d1f}
  .optrozet.kaynak{color:var(--blue);border-color:#1f3a5f;font-weight:600}
  .optrozet.aktif{background:#1f6feb33;border-color:#1f6feb;color:#cfe3ff}
  .uyari{border:1px solid var(--amber);background:#161309;color:var(--amber);border-radius:8px;padding:10px 14px;font-size:13px;margin:10px 0}
  .bilgi-not{border:1px solid #1f3a5f;background:#0f1620;color:var(--blue);border-radius:8px;padding:10px 14px;font-size:13px;margin:10px 0}
  .sonuc-ok{color:var(--green);font-family:var(--mono);font-size:12px}
  .sonuc-hata{color:var(--red);font-family:var(--mono);font-size:12px}
  footer{margin-top:26px;padding:12px 22px;border-top:1px solid var(--line);color:var(--mut);font-size:12px;display:flex;gap:16px;flex-wrap:wrap}
  .dus{color:var(--mut);font-size:12px}
  input[type=checkbox]{accent-color:var(--red);width:15px;height:15px}
  .spinner{display:inline-block;width:14px;height:14px;border:2px solid #30363d;border-top-color:var(--red);border-radius:50%;animation:dn 0.8s linear infinite;vertical-align:-2px;margin-right:6px}
  @keyframes dn{to{transform:rotate(360deg)}}
  /* ---- 5 · PERFORMANS ÖLÇER (x14) ---- */
  .perfmolcer{display:flex;gap:8px;align-items:stretch;flex-wrap:wrap;margin:12px 0}
  .adim{flex:1;min-width:170px;border:1px solid var(--line);border-radius:10px;padding:10px 12px;
    font-size:12.5px;font-weight:700;color:var(--mut);background:var(--card);text-align:center;transition:all .2s}
  .adim .no{display:inline-block;background:#21262d;border:1px solid var(--line);color:var(--txt);
    border-radius:6px;font-size:12px;padding:1px 8px;margin-right:8px}
  .adim.on{border-color:var(--red);color:var(--txt);box-shadow:0 0 0 1px #f8514922 inset}
  .adim.on .no{background:var(--red);border-color:var(--red);color:#fff}
  .adim.tik{cursor:pointer}.adim.tik:hover{border-color:#58a6ff66;color:var(--txt)}
  .adim-ok{align-self:center;color:var(--mut);font-weight:800;font-size:16px}
  .perfmetrik{display:grid;grid-template-columns:repeat(auto-fill,minmax(185px,1fr));gap:8px;margin:8px 0}
  .perfmetrik .m{border:1px solid var(--line);border-radius:9px;padding:9px 11px;background:var(--card)}
  .perfmetrik .m span{display:block;color:var(--mut);font-size:11px}
  .perfmetrik .m b{display:block;font-size:19px;margin-top:2px}
  .perfmetrik .m.kan{border-left:3px solid var(--red)}
  .perfmetrik .m.tem{border-left:3px solid var(--green)}
  .perfmetrik .m.bil{border-left:3px solid var(--blue)}
  .farktablo td.dur-iyi{color:var(--green);font-weight:800;white-space:nowrap}
  .farktablo td.dur-geri{color:var(--red);font-weight:800;white-space:nowrap}
  .farktablo td.dur-notr{color:var(--mut);white-space:nowrap}
  .farktablo td.dur-yok{color:var(--mut);white-space:nowrap}
  .farktablo td.fark-i{color:var(--green);font-weight:700;white-space:nowrap}
  .farktablo td.fark-g{color:var(--red);font-weight:700;white-space:nowrap}
</style>
</head>
<body>
<header>
  <h1>izleyici<b>Finder</b></h1>
  <span class="badge" id="vers">v—</span>
  <span class="badge mod" id="modbadge">—</span>
  <span class="badge admin" id="adminbadge">—</span>
  <span class="badge" id="dbbadge">—</span>
  <div id="skorchip"><span class="dus">GOD skoru</span><b id="skor">—</b></div>
</header>

<nav>
  <button id="tab-tarayici" class="on"><span class="num">1</span>KAN EMİCİLERİ TARAYICI</button>
  <button id="tab-kapatan"><span class="num">2</span>KAN EMİCİLERİ KAPATAN</button>
  <button id="tab-canli"><span class="num">3</span>CANLI İZLEME</button>
  <button id="tab-optimizer"><span class="num">4</span>GENİŞ OPTİMIZER</button>
  <button id="tab-performans"><span class="num">5</span>PERFORMANS ÖLÇER</button>
</nav>

<main>
<!-- ============================ 1 · TARAYICI ============================ -->
<section id="s-tarayici" class="modul on">
  <div class="satir">
    <button class="ana" id="btnTara">TAM TARAMA BAŞLAT</button>
    <select id="taraMod">
      <option value="canli">CANLI SİSTEM (Windows)</option>
      <option value="demo" selected>DEMO — vanilla (tüm kan emiciler açık)</option>
      <option value="temiz">DEMO — temiz (GOD sonrası)</option>
    </select>
    <span class="dus" id="taraDurum"></span>
  </div>

  <div class="grid">
    <div class="stat kan"><span>KAN EMİCİ</span><b id="n-kan">–</b></div>
    <div class="stat sup"><span>ŞÜPHELİ</span><b id="n-sup">–</b></div>
    <div class="stat bil"><span>BİLGİ</span><b id="n-bil">–</b></div>
    <div class="stat tem"><span>TEMİZ</span><b id="n-tem">–</b></div>
    <div class="stat"><span>TOPLAM BULGU</span><b id="n-top">–</b>
      <div class="bar"><i id="skorbar"></i></div></div>
  </div>

  <div class="panelkutu">
    <h2>Katman katman tarama sonuçları</h2>
    <div class="dus">Karta tıkla → o katmanın bulgu listesi</div>
    <div class="kattr" id="katlar"></div>
  </div>

  <div class="panelkutu">
    <h2 id="listeBaslik">Bulgu listesi</h2>
    <div class="satir">
      <input type="text" id="ara" placeholder="ara: süreç adı, görev adı, kayıt yolu, uç adı…">
      <select id="hukumFiltre">
        <option value="hepsi">tüm hükümler</option>
        <option value="KAN EMİCİ">KAN EMİCİ</option>
        <option value="ŞÜPHELİ">ŞÜPHELİ</option>
        <option value="BİLGİ">BİLGİ</option>
        <option value="TEMİZ">TEMİZ</option>
      </select>
      <select id="adetSayfa"><option>50</option><option>100</option><option>200</option></select>
    </div>
    <div id="listeAlan"></div>
    <div class="sayfalama">
      <button id="pgIlk">⏮ ilk</button><button id="pgGeri">‹ geri</button>
      <span>sayfa</span><input id="pgNo" value="1">
      <span id="pgToplam">/ ?</span><button id="pgIleri">ileri ›</button>
    </div>
  </div>

  <div class="panelkutu">
    <h2>LOG — kan emici listesini kaydet</h2>
    <div class="dus">Taramadaki tüm bulgular (hüküm, katman, neden, kapatma komutu) seçtiğin dosyaya yazılır.</div>
    <div class="satir">
      <input type="text" id="logYol" placeholder="dosya yolu (örn. C:\rapor\kan_emici.txt)">
      <select id="logBicim">
        <option value="txt">TXT — okunabilir rapor</option>
        <option value="csv">CSV — tablo (Excel)</option>
        <option value="json">JSON — makine okur</option>
      </select>
      <button class="ikincil" id="btnKaydet">DOSYAYA KAYDET</button>
      <button class="ikincil" id="btnIndir">İNDİR (tarayıcıya)</button>
    </div>
    <div class="durumsatiri" id="logDurum"></div>
  </div>
</section>

<!-- ============================ 2 · KAPATAN ============================ -->
<section id="s-kapatan" class="modul">
  <div class="bilgi-not"><b>Optimizer / winutil tarzı seçmeli kapatma:</b> katman kutularını işaretle veya
  tek tek madde seç → PLANI ÖNİZLE → UYGULA. Windows'ta yönetici olarak çalıştırılmış olmalı.</div>
  <div id="kapatUyari" class="uyari" style="display:none">Henüz tarama yok — önce <b>1·TARAYICI</b> sekmesinde TAM TARAMA çalıştır.</div>

  <div class="panelkutu">
    <h2>Kapatılacak katmanlar</h2>
    <div class="dus">İşaretli kutudaki TÜM kan emiciler plana girer (kırmızı sayı = kan emici adedi)</div>
    <div class="kattr" id="katSecim"></div>
  </div>

  <div class="panelkutu">
    <h2>Tek tek madde seçimi <span class="dus" id="katSecimBaslik"></span></h2>
    <div class="satir">
      <select id="tekKat" style="min-width:240px"></select>
      <button class="ikincil" id="btnTumunuSec">BU KATMANIN TAMAMINI SEÇ</button>
      <button class="ikincil" id="btnSecimTemizle">SEÇİMİ TEMİZLE</button>
    </div>
    <div id="tekListe"></div>
    <div class="sayfalama">
      <button id="tpGeri">‹ geri</button><span>sayfa</span><input id="tpNo" value="1"><span id="tpToplam">/ ?</span><button id="tpIleri">ileri ›</button>
    </div>
  </div>

  <div class="secimbar">
    <span class="bilgi" id="secimBilgi">0 katman · 0 madde seçili</span>
    <button class="ikincil" id="btnPlan">PLAN ÖNİZLEME (--dry)</button>
    <button class="ana" id="btnUygula">SEÇİLENLERİ KAPAT (uygula)</button>
  </div>

  <div class="panelkutu" id="planKutu" style="display:none">
    <h2>Kapatma planı</h2>
    <div class="durumsatiri" id="planDurum"></div>
    <div id="planListe"></div>
  </div>
</section>

<!-- ============================ 3 · CANLI İZLEME ============================ -->
<section id="s-canli" class="modul">
  <div class="bilgi-not"><b>Canlı izleme modu:</b> senin iznin dışındaki TCP bağlantılarını, izinsiz
  güncelleme denemelerini (süreç BAŞLARKEN yakalar: wuauclt/TrustedInstaller/BraveUpdate…),
  tetiklenen gizli görevleri (CEIP: internet yokken topla → gelince gönder), başlayan servisleri
  ve telemetri süreçlerini gerçek zamanlı yakalar.
  Wireshark'ta gördüğün o bağlantılar burada sınıflandırılarak akar.</div>

  <div class="panelkutu">
    <h2>svchost → Microsoft: kapatınca internet gider mi? (araştırma sonucu)</h2>
    <div class="dus" style="line-height:1.7">
      <b>1 · Evet, svchost benden izinsiz Microsoft'a bağlıyor.</b> Ama svchost tek süreç değil — bir <i>kabı</i>.
      İçinde onlarca servis çalışır; Wireshark'ta gördüğün bağlantı kabın içindeki <b>hangi servisin</b>
      kurduğu burada satır satır gösterilir (DiagTrack = telemetri, WpnService = bildirim,
      wuauserv = Windows Update, Dnscache = DNS…).<br>
      <b>2 · Microsoft IP'leri gerçekten sürekli değişiyor.</b> Microsoft resmî olarak IP aralıklarını
      <b>haftalık</b> yeniliyor (Azure IP Ranges and Service Tags · 2026-12-07 · changeNumber 430).
      Kanıt: eski listemizdeki 13.107.x (vortex) ve 20.190.x/20.191.x (WNS) blokları güncel resmî
      dosyada <b>YOK</b>. O yüzden asıl çözüm IP bloğu değil <b>ALAN ADI (hosts 0.0.0.0)</b> + servise özel
      güvenlik duvarı kuralı. Araç bunu <code>msip guncelle</code> ile haftalık tazeler.
      <span id="msipOzet" class="kucuk"></span><br>
      <b>3 · Kapatınca internet gitmesinin sebebi:</b> svchost'un <b>TAMAMINI</b> kapatırsan DNS İstemcisi
      (Dnscache), DHCP ve Ağ Konumu (NlaSvc) servisi de ölür → ad çözümleme durur → "internet yok" gibi
      görünür. <b>ÇÖZÜM — AKILLI KORUMA:</b> izleyiciFinder hayati servis taşıyan svchost'u <b>asla kesmez</b>;
      yalnız telemetri servislerini (DiagTrack...) tek tek kapatır + uçları hosts'ta bloklar.
      Ayrıntı: <code>docs/ARASTIRMA_svchost_ms_baglantilari.md</code>
    </div>
  </div>

  <div class="satir">
    <button class="ana" id="btnCanliBasla">İZLEMEYİ BAŞLAT</button>
    <button class="ikincil" id="btnCanliDurdur">DURDUR</button>
    <label class="anahtar" id="otomatikAnahtar"><span class="top"></span> OTOMATİK ENGELLE (AKILLI KORUMA ile)</label>
    <select id="canliSn"><option value="3">3 sn</option><option value="5" selected>5 sn</option><option value="10">10 sn</option></select>
    <span class="dus" id="canliDurum">izleme durduruldu</span>
  </div>

  <div class="grid">
    <div class="stat"><span>OLAY</span><b id="c-top">0</b></div>
    <div class="stat kan"><span>KAN EMİCİ OLAY</span><b id="c-kan">0</b></div>
    <div class="stat sup"><span>GÜNCELLEME DENEMESİ</span><b id="c-gun">0</b></div>
    <div class="stat tem"><span>ENGELLENEN</span><b id="c-eng">0</b></div>
    <div class="stat bil"><span>BİLGİ</span><b id="c-bil">0</b></div>
  </div>

  <div class="panelkutu">
    <h2>GÜNCELLEME RADARI — şu an kim güncelliyor?</h2>
    <div class="dus">Tarayıcı / uygulama / servis / otomatik zamanlayıcı / Windows Update — canlı sistemden.
    ÇALIŞIYOR = izinsiz güncelleme kanalı açık (KAN EMİCİ). <span id="radarKaynak"></span></div>
    <div id="radarAlan" class="kucuk">— radar için İZLEMEYİ BAŞLAT veya YENİLE'ye bas —</div>
    <div class="satir" style="margin-top:8px"><button class="ikincil" id="btnRadarYenile">RADARI YENİLE</button></div>
  </div>

  <div class="panelkutu">
    <h2>Canlı olay akışı</h2>
    <div class="feed" id="feed"><div class="dus" style="padding:14px">— olay yok (izlemeyi başlat) —</div></div>
  </div>

  <div class="panelkutu">
    <h2>Olay logunu kaydet</h2>
    <div class="satir">
      <input type="text" id="canliLogYol" placeholder="dosya yolu (örn. C:\rapor\izleyici_akis.tsv)">
      <select id="canliLogBicim"><option value="tsv">TSV</option><option value="csv">CSV</option><option value="json">JSON</option></select>
      <button class="ikincil" id="btnCanliKaydet">OLAYLARI KAYDET</button>
    </div>
    <div class="durumsatiri" id="canliLogDurum"></div>
  </div>
</section>

<!-- ============================ 4 · GENİŞ OPTİMIZER ============================ -->
<section id="s-optimizer" class="modul">
  <div class="bilgi-not"><b>winutil Optimizer tarzı GENİŞ MENÜ:</b> 90+ ince ayarı
  <b>aynı ekranda</b> görürsün — kategori çipleriyle süz, ara, kutuları işaretle,
  PLAN ÖNİZLE → UYGULA (veya GERİ AL). Her kutu: canlı <b>durum</b>
  (<span style="color:var(--green)">UYGULANMIŞ</span> / <span style="color:var(--red)">AÇIK</span> / ?),
  ★ önerilen, risk ve kaynak (211.351 repo kanıtı). Sürücü &amp; Donanım kategorisi
  NVIDIA · Intel · Logitech · Razer · SteelSeries · Corsair · AMD donanım telemetrisini kapsar.
  <b>YENİ · SIFIR GÜVEN:</b> "Microsoft'a %0.1 şans" profili — NCSI pasif mod (yoklama paketi sıfır),
  DoH kilidi, WNS bildirim kanalı, DEFAULT-DENY giden duvar (bilinmeyen her uç zaten kapalı).</div>

  <div class="satir">
    <button class="ikincil" id="btnOptYenile">DURUMU YENİLE</button>
    <button class="ikincil" id="btnOptOnerilen">★ ÖNERİLENLERİ SEÇ</button>
    <button class="ikincil" id="btnOptTemizle">SEÇİMİ TEMİZLE</button>
    <input type="text" id="optAra" placeholder="ince ayar ara: nvidia, telemetry, update, gizlilik…" style="min-width:230px">
    <span class="dus" id="optDurum"></span>
  </div>

  <div class="optcips" id="optCips"></div>

  <div class="grid" style="margin-top:6px">
    <div class="stat"><span>TOPLAM İNCE AYAR</span><b id="o-top">–</b></div>
    <div class="stat tem"><span>UYGULANMIŞ</span><b id="o-uyg">–</b></div>
    <div class="stat kan"><span>AÇIK (UYGULANABİLİR)</span><b id="o-acik">–</b></div>
    <div class="stat sup"><span>ÖNERİLEN ★</span><b id="o-oneri">–</b></div>
    <div class="stat"><span>SEÇİLİ</span><b id="o-sec">0</b></div>
  </div>

  <div class="optgrid" id="optGrid"></div>

  <div class="secimbar">
    <span class="bilgi" id="optSecimBilgi">0 ince ayar seçili</span>
    <button class="ikincil" id="btnOptPlan">PLAN ÖNİZLEME (--dry)</button>
    <button class="ikincil" id="btnOptGerial">SEÇİLENLERİ GERİ AL</button>
    <button class="ana" id="btnOptUygula">SEÇİLENLERİ UYGULA</button>
  </div>

  <div class="panelkutu" id="optPlanKutu" style="display:none">
    <h2>Optimizer planı</h2>
    <div class="durumsatiri" id="optPlanDurum"></div>
    <div id="optPlanListe"></div>
  </div>
</section>

<!-- ============================ 5 · PERFORMANS ÖLÇER ============================ -->
<section id="s-performans" class="modul">
  <div class="bilgi-not"><b>PERFORMANS ÖLÇER (x14):</b> "şimdiki performans" ile
  "bunların hepsini kapattıktan sonraki performans"ı <b>aynı 12 metrikle</b> ölçer,
  yan yana koyar: CPU %, RAM, süreç, <b>kan emici süreç + RAM</b>, çalışan servis,
  disk yazma/okuma MB/s, işlemci mikro skoru, DNS ms, TCP ms, uptime.
  Ölçümler kalıcıdır (<code>state/perf_once.json</code> + <code>state/perf_sonra.json</code>)
  — araç yeniden başlasa da durur. <b>Gerçek PC testi için kanıt:</b> RAPORU İNDİR (.txt).</div>

  <div class="perfmolcer">
    <div class="adim" id="perfAdim1"><span class="no">1</span>ÖLÇ 1 · ÖNCE (kan emiciler AÇIK)</div>
    <div class="adim-ok">→</div>
    <div class="adim tik" id="perfAdim2" title="4·GENİŞ OPTİMIZER'a gider"><span class="no">2</span>KAN EMİCİLERİ KAPAT (4·OPTIMIZER)</div>
    <div class="adim-ok">→</div>
    <div class="adim" id="perfAdim3"><span class="no">3</span>ÖLÇ 2 · SONRA (kapatma sonrası)</div>
    <div class="adim-ok">→</div>
    <div class="adim" id="perfAdim4"><span class="no">4</span>KARŞILAŞTIR — kan maliyeti görünür</div>
  </div>

  <div class="satir">
    <button class="ana" id="btnPerfOnce">ÖLÇ 1 · ÖNCE (kaydet)</button>
    <button class="ana" id="btnPerfSonra" style="background:linear-gradient(180deg,#1a7f37,#116329);border-color:#3fb95088">ÖLÇ 2 · SONRA (kaydet)</button>
    <button class="ikincil" id="btnPerfAnlik">ANLIK ÖLÇ (göster)</button>
    <button class="ikincil" id="btnPerfKarsilastirYenile">KARŞILAŞTIRMAYI YENİLE</button>
    <button class="ikincil" id="btnPerfRapor">RAPORU İNDİR (.txt)</button>
    <button class="ikincil" id="btnPerfSifirla">ÖLÇÜMLERİ SIFIRLA</button>
    <select id="perfMod">
      <option value="canli">CANLI SİSTEM (Windows)</option>
      <option value="demo" selected>DEMO — vanilla (kan emiciler açık)</option>
      <option value="temiz">DEMO — temiz (GOD sonrası)</option>
    </select>
    <span class="dus" id="perfDurum"></span>
  </div>

  <div class="uyari" id="perfIlerlemeKutu" style="display:none">
    <span class="spinner"></span><span id="perfIlerleme">hazırlanıyor…</span>
    <span class="dus">— ölçüm ~5-10 sn sürer (CPU 2 sn örneklem + disk 128 MB + mikro benchmark 1,2 sn + ağ)</span>
  </div>

  <div class="grid">
    <div class="stat tem"><span>ÖLÇÜM 1 · ÖNCE</span><b id="p-once">—</b></div>
    <div class="stat tem"><span>ÖLÇÜM 2 · SONRA</span><b id="p-sonra">—</b></div>
    <div class="stat kan"><span>KAN EMİCİ RAM (son ölçüm)</span><b id="p-kanram">—</b></div>
    <div class="stat bil"><span>GENEL KAZANÇ</span><b id="p-kazanc">—</b></div>
  </div>

  <div class="panelkutu" id="perfSonKutu" style="display:none">
    <h2 id="perfSonBaslik">SON ÖLÇÜM</h2>
    <div class="durumsatiri" id="perfSonMeta"></div>
    <div id="perfSonKartlar"></div>
  </div>

  <div class="panelkutu" id="perfKutu" style="display:none">
    <h2>ÖNCE vs SONRA — kan emiciler ne kadara mal oluyor?</h2>
    <div class="durumsatiri" id="perfMeta"></div>
    <div id="perfFarkTablo"></div>
    <div class="durumsatiri" id="perfOzet"></div>
  </div>
</section>
</main>

<footer>
  <span>izleyiciFinder — <span id="ftVers">v—</span> · GOD SSS TIER</span>
  <span id="ftDb">bilgi bankası: —</span>
  <span>REPO_COLLECTION_AI / iso_windows_edit / izleyiciFinder</span>
  <span id="ftKynk"></span>
</footer>

<script>
"use strict";
const $=id=>document.getElementById(id);
const esc=s=>String(s??"").replace(/&/g,"&amp;").replace(/</g,"&lt;").replace(/>/g,"&gt;");
const fmt=n=>Number(n||0).toLocaleString("tr-TR");
const MODAD={servis:"Servis",görev:"Görev (Zamanlayıcı)",reg:"Registry",kimlik:"Kimlik (GDID)",reklam:"Reklam kimliği",
 gizlilik:"Gizlilik",etw:"ETW (kernel)",sürücü:"Sürücü (kernel)",appx:"AppX (mağaza)",süreç:"Süreç",
 başlangıç:"Başlangıç",wmi:"WMI abonelik",yakalama:"Paket yakalama",minifilter:"Minifilter",mdm:"MDM kaydı",
 lsp:"LSP/DLL enjeksiyon",dns:"DNS",olay:"Olay yönlendirme",sertifika:"MITM sertifika",ağ:"Ağ",
 wu:"Windows Update","üçüncü parti":"3. parti",uç:"Uç (hosts bloğu)","güvenlik duvarı":"Güvenlik duvarı (WFP)",
 hosts:"HOSTS bloğu (tüm uçlar)",port:"Port kilidi"};
const hukumCls=h=>h==="KAN EMİCİ"?"kan":h==="ŞÜPHELİ"?"sup":h==="BİLGİ"?"bil":"tem";

const durum={tara:null,listeKat:"",sayfa:0,adet:50,toplam:0,
            secKatlar:new Set(),secIds:new Set(),tekSayfa:0,tekToplam:0};

async function api(yol,govde){
  const o=govde!==undefined?{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(govde)}:{};
  const r=await fetch(yol,o); return r.json();
}

/* ---------------- sekme yönetimi ---------------- */
function tabAc(ad){
  for(const s of document.querySelectorAll("section.modul")) s.classList.remove("on");
  for(const b of document.querySelectorAll("nav button")) b.classList.remove("on");
  $("s-"+ad).classList.add("on"); $("tab-"+ad).classList.add("on");
  if(ad==="kapatan") kapatanKontrol();
  if(ad==="canli") canliSekmeAc();
  if(ad==="optimizer"&&!optVeri) optimizerYukle();
  if(ad==="performans") performansSekmeAc();
}
async function canliSekmeAc(){   // motor sunucuda çalışıyorsa akışı otomatik bağla
  const r=await api("/api/canli/olaylar?son=0");
  if(r.calisiyor){ $("canliDurum").textContent="izleme ÇALIŞIYOR"; canliTakip(); }
  radarYenile();
}
$("tab-tarayici").onclick=()=>tabAc("tarayici");
$("tab-kapatan").onclick=()=>tabAc("kapatan");
$("tab-canli").onclick=()=>tabAc("canli");
$("tab-optimizer").onclick=()=>tabAc("optimizer");
$("tab-performans").onclick=()=>tabAc("performans");
$("perfAdim2").onclick=()=>tabAc("optimizer");   // adım 2 → optimizer sekmesi

/* ---------------- başlık / durum ---------------- */
async function basligiYenile(){
  try{
    const d=await api("/api/durum");
    $("vers").textContent="v"+d.surum;
    $("modbadge").textContent="MOD: "+d.mod;
    $("adminbadge").textContent=d.admin?"YÖNETİCİ ✓":"yönetici DEĞİL";
    $("dbbadge").textContent=fmt(d.db_toplam)+" bilgi bankası";
    $("ftVers").textContent="v"+d.surum;
    $("ftDb").textContent="bilgi bankası: "+fmt(d.db_toplam)+" giriş · "+d.repo_scanned+" repo taranmış";
    $("logYol").value=d.oneri_yol||"";
    $("canliLogYol").value=d.oneri_yol_canli||"";
    if(d.msip) $("msipOzet").innerHTML="<br>MS-IP motoru: "+esc(d.msip.ozet);
    $("taraMod").value=d.uygun_modlar.includes(d.varsayilan_mod)?d.varsayilan_mod:"demo";
    for(const op of $("taraMod").options) if(!d.uygun_modlar.includes(op.value)) op.disabled=true;
    $("perfMod").value=d.uygun_modlar.includes(d.varsayilan_mod)?d.varsayilan_mod:"demo";
    for(const op of $("perfMod").options) if(!d.uygun_modlar.includes(op.value)) op.disabled=true;
  }catch(e){ console.warn(e); }
}

/* ---------------- 1 · tarayıcı ---------------- */
$("btnTara").onclick=async()=>{
  $("btnTara").disabled=true;
  $("taraDurum").innerHTML='<span class="spinner"></span>taranıyor… (bilgi bankası 1,1M+ uç içerir — birkaç saniye)';
  await api("/api/tara",{mod:$("taraMod").value});
  taraTakip();
};
let taraZam=0;
function taraTakip(){
  clearTimeout(taraZam);
  taraZam=setTimeout(async()=>{
    const r=await api("/api/tara");
    if(r.durum==="calisiyor"){ $("taraDurum").innerHTML='<span class="spinner"></span>taranıyor…'; taraTakip(); return; }
    $("btnTara").disabled=false;
    durum.tara=r;
    $("taraDurum").innerHTML="<b>tarama bitti</b> ("+(r.sure_ms/1000).toFixed(1)+" sn · "+r.kaynak+")";
    sayilariYaz(r);
    katlariYaz(r.katmanlar||{});
  },900);
}
function sayilariYaz(r){
  $("n-kan").textContent=fmt(r.kan); $("n-sup").textContent=fmt(r.sup);
  $("n-bil").textContent=fmt(r.bil); $("n-tem").textContent=fmt(r.tem);
  $("n-top").textContent=fmt(r.toplam_bulgu);
  const s=Number(r.skor||0);
  $("skor").textContent=s+"/100";
  $("skorchip").className=s>=90?"yuksek":s>=50?"orta":"dusuk";
  $("skorbar").style.width=s+"%";
}
function katlariYaz(katmanlar){
  const alan=$("katlar"); alan.innerHTML="";
  const sirali=Object.entries(katmanlar).sort((a,b)=>(b[1].kan+b[1].sup)-(a[1].kan+a[1].sup));
  for(const [ad,k] of sirali){
    const d=document.createElement("div");
    d.className="kat"; d.dataset.kat=ad;
    d.innerHTML=`<div class="ad">${MODAD[ad]||ad}</div>
      <div class="sayi">${fmt(k.kan)}</div>
      <div class="toplam">+ ${fmt(k.sup)} şüpheli · ${fmt(k.kan+k.sup+k.bil+k.tem)} toplam</div>
      <div class="isaret">✓</div>`;
    d.onclick=()=>{ durum.listeKat=(durum.listeKat===ad?"":ad); durum.sayfa=0;
      document.querySelectorAll("#katlar .kat").forEach(x=>x.classList.toggle("on",x.dataset.kat===durum.listeKat));
      listeyiGetir(); };
    alan.appendChild(d);
  }
  listeyiGetir();
}

let listeZam=0;
function filtreOlayi(){ clearTimeout(listeZam); listeZam=setTimeout(listeyiGetir,350); }
$("ara").oninput=filtreOlayi;
$("hukumFiltre").onchange=filtreOlayi;
$("adetSayfa").onchange=()=>{durum.adet=Number($("adetSayfa").value);durum.sayfa=0;listeyiGetir();};
$("pgGeri").onclick=()=>{if(durum.sayfa>0){durum.sayfa--;listeyiGetir();}};
$("pgIleri").onclick=()=>{if(durum.sayfa<Math.ceil(durum.toplam/durum.adet)-1){durum.sayfa++;listeyiGetir();}};
$("pgIlk").onclick=()=>{durum.sayfa=0;listeyiGetir();};
$("pgNo").onchange=()=>{durum.sayfa=Math.max(0,Number($("pgNo").value)-1);listeyiGetir();};

async function listeyiGetir(){
  const q=new URLSearchParams({modul:durum.listeKat,hukum:$("hukumFiltre").value,
    ara:$("ara").value,sayfa:durum.sayfa,adet:durum.adet});
  const r=await api("/api/liste?"+q);
  durum.toplam=r.toplam;
  $("pgNo").value=durum.sayfa+1;
  $("pgToplam").textContent="/ "+fmt(Math.max(1,Math.ceil(r.toplam/durum.adet)));
  $("listeBaslik").textContent="Bulgu listesi"+(durum.listeKat?" — "+(MODAD[durum.listeKat]||durum.listeKat):"")+" ("+fmt(r.toplam)+")";
  const alan=$("listeAlan");
  if(!r.maddeler.length){ alan.innerHTML='<div class="dus" style="padding:12px">— kayıt yok —</div>'; return; }
  let h='<table><tr><th>Hüküm</th><th>Ön.</th><th>Bulgu</th><th>Katman</th></tr>';
  for(const m of r.maddeler){
    h+=`<tr><td class="hukum ${hukumCls(m.hukum)}">${m.hukum}</td><td>${m.onem}/10</td>
      <td><b>${esc(m.baslik)}</b><br><span class="dus kucuk">${esc(m.detay)}</span>
      ${m.neden?`<br><span class="kucuk">neden: ${esc(m.neden)}</span>`:""}
      ${m.kapat?`<br><code>${esc(m.kapat)}</code>`:""}</td>
      <td class="dus kucuk">${MODAD[m.modul]||m.modul}</td></tr>`;
  }
  alan.innerHTML=h+"</table>";
}

/* ---------------- 1 · log kaydet ---------------- */
$("btnKaydet").onclick=async()=>{
  const yol=$("logYol").value.trim();
  if(!yol){$("logDurum").textContent="önce dosya yolu yaz";return;}
  $("logDurum").innerHTML='<span class="spinner"></span>yazılıyor… (1M+ satır — birkaç sn)';
  const r=await api("/api/kaydet",{yol,bicim:$("logBicim").value});
  $("logDurum").innerHTML=r.ok?`<b>kaydedildi:</b> ${esc(r.yol)} — ${fmt(r.satir)} satır · ${fmt(r.boyut)} bayt`
    :`HATA: ${esc(r.hata)}`;
};
$("btnIndir").onclick=()=>{
  const b=$("logBicim").value;
  const a=document.createElement("a");
  a.href="/api/indir?bicim="+b; a.download="izleyiciFinder_rapor."+b; a.click();
  $("logDurum").innerHTML="tarayıcı indirmesi başladı";
};

/* ---------------- 2 · kapatan ---------------- */
function kapatanKontrol(){
  const varMi=durum.tara&&durum.tara.durum==="hazir";
  $("kapatUyari").style.display=varMi?"none":"block";
  if(varMi) katSecimleriYaz();
}
function katSecimleriYaz(){
  const alan=$("katSecim"); alan.innerHTML="";
  const k=durum.tara.katmanlar||{};
  const sirali=Object.entries(k).sort((a,b)=>(b[1].kan+b[1].sup)-(a[1].kan+a[1].sup)).filter(x=>x[1].kan>0);
  for(const [ad,v] of sirali){
    const d=document.createElement("div");
    d.className="kat"+(durum.secKatlar.has(ad)?" on":"");
    d.dataset.kat=ad;
    d.innerHTML=`<div class="ad">${MODAD[ad]||ad}</div><div class="sayi">${fmt(v.kan)}</div>
      <div class="toplam">kapatılabilir kan emici</div><div class="isaret">✓</div>`;
    d.onclick=()=>{ if(durum.secKatlar.has(ad))durum.secKatlar.delete(ad); else durum.secKatlar.add(ad);
      d.classList.toggle("on"); secimBilgiYaz(); };
    alan.appendChild(d);
  }
  // sahte kategoriler: hosts bloğu + port
  for(const pk of [["hosts","tüm telemetri uçlarına DNS düzeyinde 0.0.0.0"],["port","kan emici port kilidi"]]){
    const d=document.createElement("div");
    d.className="kat"+(durum.secKatlar.has(pk[0])?" on":"");
    d.dataset.kat=pk[0];
    d.innerHTML=`<div class="ad">${MODAD[pk[0]]}</div><div class="sayi">${pk[0]==="hosts"?fmt(durum.tara.hosts_boyutu||0):fmt(durum.tara.port_boyutu||0)}</div>
      <div class="toplam">${pk[1]}</div><div class="isaret">✓</div>`;
    d.onclick=()=>{ if(durum.secKatlar.has(pk[0]))durum.secKatlar.delete(pk[0]); else durum.secKatlar.add(pk[0]);
      d.classList.toggle("on"); secimBilgiYaz(); };
    alan.appendChild(d);
  }
  const sel=$("tekKat");
  if(sel.options.length===0){
    for(const [ad] of sirali){
      const o=document.createElement("option"); o.value=ad; o.textContent=MODAD[ad]||ad;
      sel.appendChild(o);
    }
    sel.onchange=()=>{durum.tekSayfa=0;tekListeGetir();};
  }
  secimBilgiYaz(); tekListeGetir();
}
function secimBilgiYaz(){
  const katSayi=durum.secKatlar.size;
  const k=durum.tara&&durum.tara.katmanlar||{};
  let katAdet=0;
  for(const m of durum.secKatlar) if(k[m]) katAdet+=k[m].kan;
  $("secimBilgi").textContent=fmt(katSayi)+" katman (≈"+fmt(katAdet)+" kan emici) · "+fmt(durum.secIds.size)+" tekil madde seçili";
}
function tekCheckbox(id,ad,hukum,ek){
  return `<td><input type="checkbox" ${durum.secIds.has(id)?"checked":""} data-id="${esc(id)}"
    onchange="this.checked?secEkle('${esc(id)}'):secCikar('${esc(id)}')"></td>`;
}
window.secEkle=id=>{durum.secIds.add(id);secimBilgiYaz();};
window.secCikar=id=>{durum.secIds.delete(id);secimBilgiYaz();};

async function tekListeGetir(){
  const kat=$("tekKat").value; if(!kat){$("tekListe").innerHTML="";return;}
  const q=new URLSearchParams({modul:kat,hukum:"KAN EMİCİ",ara:"",sayfa:durum.tekSayfa,adet:50});
  const r=await api("/api/liste?"+q);
  durum.tekToplam=r.toplam;
  $("katSecimBaslik").textContent="— "+(MODAD[kat]||kat)+" ("+fmt(r.toplam)+" kan emici)";
  $("tpNo").value=durum.tekSayfa+1;
  $("tpToplam").textContent="/ "+fmt(Math.max(1,Math.ceil(r.toplam/50)));
  let h='<table><tr><th>seç</th><th>Ön.</th><th>Kan emici</th></tr>';
  for(const m of r.maddeler)
    h+=`<tr>${tekCheckbox(m.id)}<td>${m.onem}/10</td>
      <td><b>${esc(m.baslik)}</b><br><span class="dus kucuk">${esc(m.detay)}</span>
      ${m.kapat?`<br><code>${esc(m.kapat)}</code>`:""}</td></tr>`;
  $("tekListe").innerHTML=h+"</table>";
}
$("tpGeri").onclick=()=>{if(durum.tekSayfa>0){durum.tekSayfa--;tekListeGetir();}};
$("tpIleri").onclick=()=>{if(durum.tekSayfa<Math.ceil(durum.tekToplam/50)-1){durum.tekSayfa++;tekListeGetir();}};
$("btnTumunuSec").onclick=async()=>{
  const kat=$("tekKat").value; if(!kat)return;
  const r=await api("/api/liste?"+new URLSearchParams({modul:kat,hukum:"KAN EMİCİ",ara:"",sayfa:0,adet:200}));
  let n=0; for(const m of r.maddeler){durum.secIds.add(m.id);n++;}
  if(r.toplam>200) durum.secKatlar.add(kat);
  secimBilgiYaz(); tekListeGetir();
  if(r.toplam>200) alert("Bu katmanda "+r.toplam+" kan emici var — ilk 200 tekil eklendi, kalanları kapsamak için KATMAN kutusu da işaretlendi.");
};
$("btnSecimTemizle").onclick=()=>{durum.secKatlar.clear();durum.secIds.clear();
  document.querySelectorAll("#katSecim .kat").forEach(x=>x.classList.remove("on"));secimBilgiYaz();tekListeGetir();};

async function kapatGonder(uygula){
  const body={moduller:[...durum.secKatlar],ids:[...durum.secIds],hosts:durum.secKatlar.has("hosts"),
    portlar:durum.secKatlar.has("port"),uygula,perm:false};
  if(!body.moduller.length&&!body.ids.length&&!body.hosts&&!body.portlar){alert("Önce katman veya madde seç.");return;}
  if(uygula&&!confirm("SEÇİLEN KAN EMİCİLER KAPATILACAK.\n\n"+body.moduller.join(", ")+"\n\nEmin misin?"))return;
  $("planDurum").innerHTML='<span class="spinner"></span>plan üretiliyor…';
  const r=await api("/api/kapat",body);
  $("planKutu").style.display="block";
  $("planDurum").innerHTML="<b>"+r.plan_adim+" adım</b>"+(r.uygulandi?" — UYGULANDI: "+r.uygulanan+" ok · "+r.hata+" hata":" — önizleme (uygula için onayla)");
  let h='<table><tr><th>Tür</th><th>Komut</th><th>Açıklama</th><th>Sonuç</th></tr>';
  for(const p of r.plan)
    h+=`<tr><td class="dus">${esc(p.tur)}</td><td><code>${esc(p.komut).slice(0,160)}</code></td>
      <td class="kucuk dus">${esc(p.aciklama).slice(0,120)}</td><td>${p.tamam===undefined?"":(p.tamam?'<span class="sonuc-ok">OK</span>':'<span class="sonuc-hata">HATA</span>')}</td></tr>`;
  $("planListe").innerHTML=h+"</table>";
}
$("btnPlan").onclick=()=>kapatGonder(false);
$("btnUygula").onclick=()=>kapatGonder(true);

/* ---------------- 4 · GENİŞ OPTİMIZER ---------------- */
let optVeri=null, optKat="", optSec=new Set();
async function optimizerYukle(){
  $("optDurum").innerHTML='<span class="spinner"></span>durum okunuyor…';
  try{
    optVeri=await api("/api/optimizer");
    $("optDurum").innerHTML="kaynak: <b>"+esc(optVeri.kaynak)+"</b>";
    optCiz();
  }catch(e){ $("optDurum").textContent="yüklenemedi: "+e; }
}
$("btnOptYenile").onclick=optimizerYukle;

function optCipsCiz(){
  const a=$("optCips"); a.innerHTML="";
  const k=optVeri.kategoriler||{};
  const hepsi=document.createElement("button");
  hepsi.textContent="TÜMÜ"; hepsi.className=optKat===""?"on":"";
  hepsi.innerHTML="TÜMÜ <span class='s'>"+fmt(optVeri.toplam)+"</span>";
  hepsi.onclick=()=>{optKat="";optCiz();};
  a.appendChild(hepsi);
  for(const [ad,sayi] of Object.entries(k)){
    const b=document.createElement("button");
    b.className=optKat===ad?"on":"";
    b.innerHTML=esc(ad)+" <span class='s'>"+fmt(sayi)+"</span>";
    b.onclick=()=>{optKat=optKat===ad?"":ad;optCiz();};
    a.appendChild(b);
  }
}

function optKutuCiz(t){
  const sec=optSec.has(t.id);
  const dur=t.durum==="uygulanmis"?"<span class='optrozet dur-uygulanmis'>UYGULANMIŞ ✓</span>"
           :t.durum==="acik"?"<span class='optrozet dur-acik'>AÇIK — kan emiyor</span>"
           :"<span class='optrozet'>? bilinmiyor</span>";
  const risk=t.risk?"<span class='optrozet risk-"+(t.risk==="yüksek"?"yuksek":t.risk==="orta"?"orta":"") +"'>risk: "+esc(t.risk)+"</span>":"";
  const oneri=t.onerilen?"<span class='optrozet oneri'>★ önerilen</span>":"";
  const gerial=t.geri_al_var?"<span class='optrozet'>geri al var</span>":"";
  return `<div class="optkutu${sec?" on":""}" data-id="${esc(t.id)}">
    <div class="ust"><input type="checkbox" ${sec?"checked":""}>
      <div><div class="ad">${esc(t.ad)}</div>
      <div class="acik">${esc(t.aciklama)}</div></div></div>
    <div class="alt">${dur}${oneri}${risk}${gerial}
      <span class='optrozet kaynak'>${esc(t.kaynak)}</span></div>
  </div>`;
}

function optCiz(){
  if(!optVeri) return;
  optCipsCiz();
  const ara=$("optAra").value.trim().toLowerCase();
  const liste=optVeri.tweaks.filter(t=>
    (!optKat||t.kategori===optKat)&&
    (!ara||(t.ad+" "+t.aciklama+" "+t.kategori).toLowerCase().includes(ara)));
  $("optGrid").innerHTML=liste.map(optKutuCiz).join("")||'<div class="dus" style="padding:14px">— eşleşen ince ayar yok —</div>';
  for(const kutu of document.querySelectorAll("#optGrid .optkutu")){
    kutu.onclick=e=>{ const id=kutu.dataset.id;
      if(e.target.tagName==="INPUT") return;
      optSec.has(id)?optSec.delete(id):optSec.add(id); optCiz(); };
    kutu.querySelector("input").onclick=e=>{ const id=kutu.dataset.id;
      e.target.checked?optSec.add(id):optSec.delete(id); kutu.classList.toggle("on",e.target.checked); optSayilar(); };
  }
  optSayilar();
}
function optSayilar(){
  const t=optVeri.tweaks;
  $("o-top").textContent=fmt(t.length);
  $("o-uyg").textContent=fmt(t.filter(x=>x.durum==="uygulanmis").length);
  $("o-acik").textContent=fmt(t.filter(x=>x.durum==="acik").length);
  $("o-oneri").textContent=fmt(t.filter(x=>x.onerilen).length);
  $("o-sec").textContent=fmt(optSec.size);
  $("optSecimBilgi").textContent=fmt(optSec.size)+" ince ayar seçili";
}
let optAraZ=0;
$("optAra").oninput=()=>{clearTimeout(optAraZ);optAraZ=setTimeout(optCiz,300);};
$("btnOptOnerilen").onclick=()=>{
  for(const t of optVeri.tweaks) if(t.onerilen) optSec.add(t.id);
  optCiz();
};
$("btnOptTemizle").onclick=()=>{optSec.clear();optCiz();};

async function optGonder(uygula,geriAl){
  if(!optSec.size){alert("Önce ince ayar seç.");return;}
  const ids=[...optSec];
  if(uygula&&!confirm((geriAl?"GERİ ALINACAK\n":"UYGULANACAK\n")+ids.length+" ince ayar.\nEmin misin?"))return;
  $("optPlanDurum").innerHTML='<span class="spinner"></span>plan üretiliyor…';
  const r=await api("/api/optimizer/uygula",{ids,uygula,geri_al:geriAl});
  $("optPlanKutu").style.display="block";
  $("optPlanDurum").innerHTML="<b>"+r.plan_adim+" adım</b>"+(r.uygulandi
    ?" — UYGULANDI: "+r.uygulanan+" ok · "+r.hata+" hata"
    :" — önizleme (uygula için onayla)")+(r.not?"<br><span class='kucuk'>"+esc(r.not)+"</span>":"");
  let h='<table><tr><th>Tür</th><th>Komut</th><th>Açıklama</th><th>Sonuç</th></tr>';
  for(const p of r.plan)
    h+=`<tr><td class="dus">${esc(p.tur)}</td><td><code>${esc(p.komut).slice(0,150)}</code></td>
      <td class="kucuk dus">${esc(p.aciklama).slice(0,150)}</td>
      <td>${p.tamam===undefined?"":(p.tamam?'<span class="sonuc-ok">OK</span>':'<span class="sonuc-hata">HATA</span>')}</td></tr>`;
  $("optPlanListe").innerHTML=h+"</table>";
  if(r.uygulandi) optimizerYukle();
}
$("btnOptPlan").onclick=()=>optGonder(false,false);
$("btnOptUygula").onclick=()=>optGonder(true,false);
$("btnOptGerial").onclick=()=>optGonder(true,true);

/* ---------------- 3 · güncelleme radarı ---------------- */
async function radarYenile(){
  try{
    const r=await api("/api/canli/guncelleme");
    $("radarKaynak").textContent="(kaynak: "+r.kaynak+")";
    const a=$("radarAlan");
    if(!r.satirlar.length){ a.innerHTML='<div class="dus" style="padding:12px">— güncelleme kanalı bulunamadı (temiz sistem) —</div>'; return; }
    let h='<table><tr><th>Kategori</th><th>Öğe</th><th>Durum</th><th>Hüküm</th></tr>';
    for(const s of r.satirlar)
      h+=`<tr><td class="dus">${esc(s.kategori)}</td>
        <td><b>${esc(s.oge)}</b><br><span class="dus kucuk">${esc(s.neden)}</span></td>
        <td class="kucuk">${esc(s.durum)}</td>
        <td><span class="hukum ${hukumCls(s.hukum)}">${esc(s.hukum)}</span></td></tr>`;
    a.innerHTML=h+"</table>";
  }catch(e){ console.warn(e); }
}
$("btnRadarYenile").onclick=radarYenile;

/* ---------------- 3 · canlı izleme ---------------- */
let canliZam=0;
$("btnCanliBasla").onclick=async()=>{
  await api("/api/canli/basla",{sn:Number($("canliSn").value)});
  $("canliDurum").textContent="izleme ÇALIŞIYOR"; canliTakip(); radarYenile();
};
$("btnCanliDurdur").onclick=async()=>{
  await api("/api/canli/durdur",{}); clearTimeout(canliZam);
  $("canliDurum").textContent="izleme durduruldu";
};
$("otomatikAnahtar").onclick=async()=>{
  const yeni=!$("otomatikAnahtar").classList.contains("on");
  await api("/api/canli/otomatik",{on:yeni});
  $("otomatikAnahtar").classList.toggle("on",yeni);
};
$("btnCanliKaydet").onclick=async()=>{
  const yol=$("canliLogYol").value.trim();
  if(!yol){$("canliLogDurum").textContent="önce dosya yolu yaz";return;}
  const r=await api("/api/canli/kaydet",{yol,bicim:$("canliLogBicim").value});
  $("canliLogDurum").innerHTML=r.ok?`<b>kaydedildi:</b> ${esc(r.yol)} — ${fmt(r.satir)} satır`
    :`HATA: ${esc(r.hata)}`;
};
function canliTakip(){
  clearTimeout(canliZam);
  canliZam=setTimeout(async()=>{
    const r=await api("/api/canli/olaylar?son=0");
    $("c-top").textContent=fmt(r.toplam); $("c-kan").textContent=fmt(r.kan);
    $("c-eng").textContent=fmt(r.engellenen); $("c-bil").textContent=fmt(r.bilgi||0);
    $("c-gun").textContent=fmt(r.guncelleme||0);
    $("otomatikAnahtar").classList.toggle("on",r.otomatik);
    if(r.calisiyor){ $("canliDurum").textContent="izleme ÇALIŞIYOR"; }
    else{ $("canliDurum").textContent="izleme durduruldu"; return; }
    const f=$("feed");
    if(!r.olaylar.length){ f.innerHTML='<div class="dus" style="padding:14px">— olay bekleniyor —</div>'; }
    else{
      let h="";
      for(const o of r.olaylar){
        h+=`<div class="olay ${hukumCls(o.hukum)}">
          <div class="ust"><span class="zaman">${esc(o.saat)}</span>
          <span class="tur">${esc(o.tur)}</span><b>${esc(o.surec)}</b>
          <span class="hedef">${esc(o.hedef)}</span></div>
          <div class="kucuk">${esc(o.neden)}</div>
          <div class="kucuk"><b style="color:inherit" class="hukum ${hukumCls(o.hukum)}">${esc(o.sinif)}</b>${o.aksiyon?` — <span class="aksiyon">${esc(o.aksiyon)}</span>`:""}</div>
        </div>`;
      }
      f.innerHTML=h;
    }
    canliTakip();
  },2000);
}

/* ---------------- 5 · performans ölçer (x14) ---------------- */
const perfSayı=n=>{const v=Number(n);return Number.isFinite(v)?v.toLocaleString("tr-TR",{maximumFractionDigits:1}):"—"};
const perfYuz=(v,p)=>Number(v)>=0?perfSayı(v)+(p||""):"çevrimdışı";
const perfUptime=sn=>{sn=Number(sn)||0;const h=Math.floor(sn/3600),m=Math.floor(sn%3600/60);return h>0?`${h} sa ${m} dk`:`${m} dk`};
let perfOlcuyor=false,perfZam=0;

function perfKartYaz(o){
  const k=[
    {ad:"CPU kullanımı",v:perfYuz(o.cpu_yuzde," %"),cls:Number(o.cpu_yuzde)>50?"kan":"tem"},
    {ad:"RAM kullanılıyor",v:perfSayı(o.ram_kullanilan_mb)+" MB",cls:"tem"},
    {ad:"Boş RAM",v:perfSayı(o.ram_bos_mb)+" MB",cls:"tem"},
    {ad:"Toplam süreç",v:perfSayı(o.surec_sayisi),cls:""},
    {ad:"KAN EMİCİ SÜREÇ",v:perfSayı(o.kan_surec_sayisi)+" adet",cls:Number(o.kan_surec_sayisi)>0?"kan":"tem"},
    {ad:"KAN EMİCİ RAM",v:perfSayı(o.kan_ram_mb)+" MB",cls:Number(o.kan_ram_mb)>0?"kan":"tem"},
    {ad:"Çalışan servis",v:perfSayı(o.servis_calisan),cls:""},
    {ad:"Disk yazma",v:perfYuz(o.disk_yazma_mbs," MB/s"),cls:"bil"},
    {ad:"Disk okuma",v:perfYuz(o.disk_okuma_mbs," MB/s"),cls:"bil"},
    {ad:"İşlemci mikro skoru",v:fmt(o.mikro_skor)+" işlem/s",cls:"bil"},
    {ad:"DNS çözümleme",v:perfYuz(o.dns_ms," ms"),cls:"bil"},
    {ad:"TCP bağlantı kurma",v:perfYuz(o.tcp_ms," ms"),cls:"bil"},
    {ad:"Açık kalma süresi",v:perfUptime(o.uptime_sn),cls:""},
  ];
  let h='<div class="perfmetrik">';
  for(const m of k) h+=`<div class="m ${m.cls}"><span>${esc(m.ad)}</span><b>${esc(m.v)}</b></div>`;
  h+="</div>";
  if(o.kan_surecler&&o.kan_surecler.length)
    h+=`<div class="kucuk muted">KAN EMİCİLER: ${o.kan_surecler.map(esc).join(" · ")}</div>`;
  if(Number(o.kan_surec_sayisi)>0)
    h+=`<div class="uyari" style="margin-top:8px">TAHMİNİ ETKİ: bu ${fmt(o.kan_surec_sayisi)} kan emici süreç kapatılınca ~<b>${perfSayı(o.kan_ram_mb)} MB</b> RAM doğrudan serbest kalır — artı servis katmanı (CPU/kesme/disk arka plan yükü). Adım: ÖLÇ 1 · ÖNCE → 4·OPTIMIZER ile kapat → ÖLÇ 2 · SONRA.</div>`;
  return h;
}

async function perfDurumYenile(){
  const d=await api("/api/perf/durum");
  $("p-once").textContent=d.once_var?"VAR ✓":"YOK";
  $("p-sonra").textContent=d.sonra_var?"VAR ✓":"YOK";
  $("perfAdim1").classList.toggle("on",d.once_var);
  $("perfAdim3").classList.toggle("on",d.sonra_var);
  $("perfAdim4").classList.toggle("on",d.once_var&&d.sonra_var);
  if(d.olcuyor){
    $("perfIlerlemeKutu").style.display="";
    $("perfIlerleme").textContent=d.ilerleme&&d.ilerleme!=="bitti"?d.ilerleme:"hazırlanıyor…";
  } else $("perfIlerlemeKutu").style.display="none";
  if(d.son_olcum){
    $("perfSonKutu").style.display="";
    const etiket=d.son_kayitli
      ?(d.son_tur==="once"?"ÖLÇÜM 1 · ÖNCE (kaydedildi — state/perf_once.json)":"ÖLÇÜM 2 · SONRA (kaydedildi — state/perf_sonra.json)")
      :"ANLIK ÖLÇÜM (kaydedilmedi)";
    $("perfSonBaslik").textContent="SON ÖLÇÜM — "+etiket;
    $("perfSonMeta").innerHTML=`${esc(d.son_olcum.kaynak)} · ${esc(d.son_olcum.zaman)} · ölçüm ${perfSayı((Number(d.son_olcum.sure_ms)||0)/1000)} sn`+
      (d.son_olcum.admin?" · <b>yönetici ✓</b>":" · <b style='color:var(--amber)'>YÖNETİCİ DEĞİL — bazı ölçümler eksik kalabilir</b>");
    $("perfSonKartlar").innerHTML=perfKartYaz(d.son_olcum);
    $("p-kanram").textContent=perfSayı(d.son_olcum.kan_ram_mb)+" MB";
  }
  return d;
}

async function perfKarsilastir(){
  const k=await api("/api/perf/karsilastir");
  if(!k.once_var||!k.sonra_var){
    $("perfKutu").style.display="none";
    if(!perfOlcuyor) $("perfDurum").textContent=k.once_var?"ÖNCE var — şimdi kan emicileri kapat, sonra ÖLÇ 2 · SONRA'ya bas":"ÖLÇ 1 · ÖNCE ile başla (ölçüm ~10 sn)";
    return k;
  }
  $("perfKutu").style.display="";
  $("perfMeta").innerHTML=`ÖNCE: ${esc(k.once.kaynak)} · ${esc(k.once.zaman)} &nbsp;→&nbsp; SONRA: ${esc(k.sonra.kaynak)} · ${esc(k.sonra.zaman)}`;
  let h='<table class="farktablo"><tr><th>Metrik</th><th>ÖNCE</th><th>SONRA</th><th>FARK</th><th>DURUM</th></tr>';
  for(const s of k.satirlar){
    const yuz=s.once>0?` (${s.fark_pct>0?"+":""}${perfSayı(s.fark_pct)}%)`:"";
    const f=s.gecerli?`${s.fark>0?"+":""}${perfSayı(s.fark)} ${esc(s.birim)}${yuz}`:"—";
    const fCls=!s.gecerli?"dur-yok":s.durum===1?"fark-i":s.durum===-1?"fark-g":"dur-notr";
    const dur=!s.gecerli?"<td class='dur-yok'>ölçülemedi</td>"
      :s.durum===1?"<td class='dur-iyi'>İYİLEŞME</td>"
      :s.durum===-1?"<td class='dur-geri'>GERİLEME</td>"
      :"<td class='dur-notr'>değişim yok</td>";
    h+=`<tr><td>${esc(s.ad)}</td><td>${perfYuz(s.once," "+s.birim)}</td><td>${perfYuz(s.sonra," "+s.birim)}</td><td class="${fCls}">${f}</td>${dur}</tr>`;
  }
  h+="</table>";
  $("perfFarkTablo").innerHTML=h;
  const kz=Math.round(k.genel_kazanc_pct);
  $("p-kazanc").textContent="%"+(kz>=0?"+":"")+kz;
  $("perfOzet").innerHTML=`<b>${k.iyilesme}</b> iyileşme · <b>${k.gerileme}</b> gerileme · ${k.notr} değişim yok · ${k.gecersiz} ölçülemedi<br>${esc(k.ozet)}`;
  return k;
}

function perfButonKilitle(k){
  for(const id of ["btnPerfOnce","btnPerfSonra","btnPerfAnlik"]) $(id).disabled=k;
}

async function perfOlc(tur){
  if(perfOlcuyor) return;
  perfOlcuyor=true; perfButonKilitle(true);
  $("perfDurum").textContent=tur==="once"?"ÖLÇÜM 1 (ÖNCE) başladı…"
    :tur==="sonra"?"ÖLÇÜM 2 (SONRA) başladı…":"ANLIK ölçüm başladı…";
  try{ await api("/api/perf/olc",{tur,mod:$("perfMod").value}); }catch(e){}
  clearTimeout(perfZam);
  const takip=async()=>{
    let d=null;
    try{ d=await perfDurumYenile(); }catch(e){}
    if(d&&d.olcuyor){ perfZam=setTimeout(takip,700); return; }
    perfOlcuyor=false; perfButonKilitle(false);
    if(d&&d.son_olcum){
      $("perfDurum").textContent=(d.son_kayitli?(d.son_tur==="once"?"ÖLÇÜM 1 (ÖNCE)":"ÖLÇÜM 2 (SONRA)"):"ANLIK ölçüm")+" tamam ✓ ("+perfSayı(Number(d.son_olcum.sure_ms)/1000)+" sn)";
      if(d.son_kayitli&&d.son_tur==="once")
        $("perfDurum").textContent+=" — şimdi 4·OPTIMIZER / 2·KAPATAN ile kapat, sonra ÖLÇ 2 · SONRA";
    } else $("perfDurum").textContent="ölçüm tamamlandı";
    perfKarsilastir();
  };
  perfZam=setTimeout(takip,700);
}

$("btnPerfOnce").onclick=()=>perfOlc("once");
$("btnPerfSonra").onclick=()=>perfOlc("sonra");
$("btnPerfAnlik").onclick=()=>perfOlc("anlik");
$("btnPerfKarsilastirYenile").onclick=()=>{ perfDurumYenile(); perfKarsilastir(); };
$("btnPerfSifirla").onclick=async()=>{
  const r=await api("/api/perf/sifirla",{});
  $("perfDurum").textContent=r.ok?"ölçümler sıfırlandı — yeni ölçüme hazır":"silinecek kayıt yoktu";
  $("perfKutu").style.display="none"; $("perfSonKutu").style.display="none";
  $("p-once").textContent="—"; $("p-sonra").textContent="—";
  $("p-kanram").textContent="—"; $("p-kazanc").textContent="—";
  perfDurumYenile();
};
$("btnPerfRapor").onclick=async()=>{
  const d=await api("/api/perf/durum");
  if(!(d.once_var&&d.sonra_var)){
    $("perfDurum").textContent="rapor için ÖLÇ 1 (ÖNCE) ve ÖLÇ 2 (SONRA) ikisi de gerekli";
    return;
  }
  window.location="/api/perf/rapor";
};

async function performansSekmeAc(){
  try{ await perfDurumYenile(); }catch(e){}
  perfKarsilastir();
}

/* ---------------- açılış ---------------- */
basligiYenile();
(async()=>{ const r=await api("/api/tara");
  if(r.durum==="hazir"){ durum.tara=r; sayilariYaz(r); katlariYaz(r.katmanlar||{}); }
  if(r.durum==="calisiyor") taraTakip();
})();
</script>
</body>
</html>

)izweb10raw";
    (void)PANEL;
    return PANEL;
}

}  // namespace data
}  // namespace iz
