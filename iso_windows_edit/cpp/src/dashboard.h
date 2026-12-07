// dashboard.h — ÜRETİLDİ (scripts/gen_cpp_data.py) — ELLE DEĞİŞTİRME
#pragma once
#include <cstddef>
namespace iwx { namespace gui {
const char* DASHBOARD_HTML = R"IWXHTML(<!DOCTYPE html>
<html lang="tr">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>IWX — Windows ISO Kontrolcüsü</title>
<style>
:root{--bg:#0d1117;--card:#161b22;--border:#30363d;--fg:#e6edf3;--mut:#8b949e;
--blue:#58a6ff;--green:#3fb950;--red:#f85149;--yellow:#d29922;--purple:#bc8cff}
*{box-sizing:border-box}
body{margin:0;font-family:system-ui,-apple-system,"Segoe UI",sans-serif;
background:var(--bg);color:var(--fg);line-height:1.55}
header{padding:20px 28px;border-bottom:1px solid var(--border);display:flex;
align-items:center;gap:14px;flex-wrap:wrap}
header h1{margin:0;font-size:20px;color:var(--blue)}
header .tag{font-size:12px;color:var(--mut)}
nav{display:flex;gap:8px;padding:14px 28px;border-bottom:1px solid var(--border)}
nav button{background:var(--card);color:var(--fg);border:1px solid var(--border);
padding:8px 18px;border-radius:8px;cursor:pointer;font-size:14px}
nav button.active{border-color:var(--blue);color:var(--blue)}
main{padding:22px 28px;max-width:1200px;margin:0 auto}
section{display:none}section.show{display:block}
.grid{display:grid;grid-template-columns:repeat(auto-fill,minmax(240px,1fr));gap:14px}
.card{background:var(--card);border:1px solid var(--border);border-radius:10px;padding:16px}
.card h3{margin:0 0 8px;font-size:14px;color:var(--blue)}
.card .big{font-size:30px;font-weight:700}
.card .sub{font-size:12px;color:var(--mut)}
table{width:100%;border-collapse:collapse;font-size:13px;margin-top:10px}
td,th{padding:7px 10px;border-bottom:1px solid #21262d;text-align:left;vertical-align:top}
th{color:var(--mut);font-weight:600;font-size:12px;text-transform:uppercase}
.pass{color:var(--green)}.fail{color:var(--red)}.warn{color:var(--yellow)}
.skip{color:var(--mut)}
.pill{display:inline-block;padding:2px 10px;border-radius:99px;font-size:11px;
border:1px solid var(--border)}
.pill.b{border-color:var(--blue);color:var(--blue)}
.pill.g{border-color:var(--green);color:var(--green)}
.pill.y{border-color:var(--yellow);color:var(--yellow)}
.pill.r{border-color:var(--red);color:var(--red)}
.pill.p{border-color:var(--purple);color:var(--purple)}
button.run{background:#238636;border:1px solid #2ea043;color:#fff;padding:9px 18px;
border-radius:8px;cursor:pointer;font-size:14px;margin:4px 6px 4px 0}
button.run:hover{background:#2ea043}
select,input[type=text]{background:var(--bg);border:1px solid var(--border);
color:var(--fg);padding:8px 10px;border-radius:8px}
.bar{height:10px;background:#21262d;border-radius:5px;overflow:hidden;margin:8px 0}
.bar>div{height:100%;background:linear-gradient(90deg,var(--red),var(--yellow),var(--green))}
pre{background:var(--bg);border:1px solid var(--border);border-radius:8px;
padding:12px;overflow:auto;font-size:12px}
.muted{color:var(--mut);font-size:12px}
h2{font-size:17px;color:var(--blue);margin:22px 0 10px}
h2:first-child{margin-top:0}
.flow{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin:10px 0}
.flow .step{background:var(--card);border:1px solid var(--border);border-radius:8px;
padding:8px 14px;font-size:13px}
.flow .arrow{color:var(--mut)}
details{border:1px solid var(--border);border-radius:8px;padding:10px 14px;margin:8px 0}
summary{cursor:pointer;font-weight:600;font-size:13px}
code{background:#21262d;padding:1px 6px;border-radius:5px;font-size:12px}
</style>
</head>
<body>
<header>
<h1>IWX — Windows ISO Kontrolcüsü</h1>
<span class="tag">C++ tek ikili · gömülü veri tabanı · v<span id="ver">?</span></span>
<span class="tag" id="dbinfo"></span>
</header>
<nav>
<button class="active" data-tab="plan">① Ne Yapacağız</button>
<button data-tab="live">② Ne Oluyor</button>
<button data-tab="done">③ Ne Yaptık</button>
</nav>
<main>

<!-- =========== 1. PLAN =========== -->
<section id="tab-plan" class="show">
<h2>Hat (pipeline) — ISO'dan kanıta</h2>
<div class="flow">
<div class="step">🔍 Denetle (audit)</div><span class="arrow">→</span>
<div class="step">🔒 Kilitle (kill switch)</div><span class="arrow">→</span>
<div class="step">🛡️ Üret (hosts/fw/betik)</div><span class="arrow">→</span>
<div class="step">👁️ İzle (monitor)</div><span class="arrow">→</span>
<div class="step">✅ Doğrula (verify/tshark)</div>
</div>
<p class="muted">Editli ISO'ları parmak iziyle tanır, kalan telemetriyi kapatır,
svchost'un içindeki suçlu servisi bulur, update'in geri açılmasını bekçiyle önler.</p>

<h2>Gömülü veri tabanı</h2>
<div class="grid" id="stats"></div>

<h2>Kapanış matrisi (profil seç)</h2>
<div class="card">
<p>Profil: <select id="profile">
<option value="safe">safe — risk yok</option>
<option value="aggressive" selected>aggressive — önerilen</option>
<option value="maximum">maximum — update dahil her şey (GÜVENLİK UYARISI)</option>
</select>
<button class="run" onclick="loadPlan()">Plânı göster</button></p>
<div id="plan"></div>
</div>

<h2>svchost hilesi çözümü (x3.3)</h2>
<div class="card"><div id="svchost">yükleniyor…</div></div>
</section>

<!-- =========== 2. CANLI =========== -->
<section id="tab-live">
<h2>Denetim çalıştır</h2>
<div class="card">
<p>
<select id="target">
<option value="vanilla">vanilla Windows 11 (simülasyon)</option>
<option value="editli">editli imaj — Atlas benzeri (simülasyon)</option>
</select>
<button class="run" onclick="runAudit()">🔍 Denetle</button>
<span class="muted">Canlı Windows'ta: <code>iwx audit iwx-live.json</code> (önce
tools/IWX-LiveAudit.ps1)</span>
</p>
<div id="audit-result"></div>
</div>
<h2>Update geri açılma bekçisi</h2>
<div class="card">
<p class="muted">Windows'ta <code>iwx monitor wuwatch</code> servisi izler;
wuauserv geri açılırsa anında kapatır + loglar. Aşağıda watchdog betiğini üret:</p>
<button class="run" onclick="genWatchdog()">🛡️ IWX-Watchdog.ps1 üret</button>
<div id="watchdog"></div>
</div>
<h2>Kernel / ETW tarafı</h2>
<div class="card"><div id="drivers">yükleniyor…</div></div>
</section>

<!-- =========== 3. NE YAPTIK =========== -->
<section id="tab-done">
<h2>Bu oturumda üretilenler</h2>
<div class="card"><div id="done">Henüz bir şey üretilmedi — ② sekmesinden başla.
Üretilen her dosya burada listelenir.</div></div>
<h2>Kanıt zinciri</h2>
<div class="card">
<p class="muted">Doğrulama döngüsü: <code>iwx verify --seconds 120</code> (tshark ile
2 dk dinle → kalan telemetriyi sınıfla). Raporlar <code>iwx-rapor/</code> dizinine yazılır:
skor + JSON + HTML + pcap sınıflandırması. sysdelta: <code>iwx verify delta</code>
(taban al → yeniden başlat → fark: ne geri açılmış?).</p>
</div>
</section>

</main>
<script>
let SESSION = [];
const $ = s => document.querySelector(s);
async function api(p){const r = await fetch(p); return r.json();}

function esc(s){return String(s).replace(/&/g,'&amp;').replace(/</g,'&lt;').replace(/>/g,'&gt;');}

async function init(){
  const v = await api('/api/version');
  $('#ver').textContent = v.version;
  $('#dbinfo').textContent = 'veri tabanı: ' + v.entries + ' kayıt · ' + v.domains + ' alan adı';
  const st = await api('/api/stats');
  $('#stats').innerHTML = Object.entries(st).map(([k,v]) =>
    `<div class="card"><div class="big">${v}</div><div class="sub">${k}</div></div>`).join('');
  const sv = await api('/api/svchost');
  $('#svchost').innerHTML = '<table><tr><th>Servis (svchost içinde)</th><th>Ne gönderiyor</th><th>Çözüm</th></tr>' +
    sv.map(m=>`<tr><td><b>${esc(m.service)}</b><br><span class="muted">${esc(m.group)}</span></td>
    <td>${esc(m.what)}</td><td class="pass">${esc(m.fix)}</td></tr>`).join('') + '</table>';
  const dr = await api('/api/drivers');
  $('#drivers').innerHTML = dr.map(d =>
    `<details><summary>${esc(d.name)} <span class="pill y">${esc(d.kind)}</span></summary>
    <p>${esc(d.what)}</p><p class="muted"><b>Denetle:</b> <code>${esc(d.check)}</code></p>
    <p class="muted"><b>Çözüm:</b> ${esc(d.fix)} · <b>risk:</b> ${esc(d.risk)}</p></details>`).join('');
}

async function loadPlan(){
  const p = $('#profile').value;
  const pl = await api('/api/plan?profile=' + p);
  let html = `<table><tr><th>Modül</th><th>Kapsam</th><th>Adet</th></tr>`;
  for (const row of pl.modules)
    html += `<tr><td><b>${esc(row.module)}</b></td><td>${esc(row.scope)}</td><td>${row.count}</td></tr>`;
  html += '</table><p class="muted">Üretim komutları: ' +
    '<code>iwx gen powershell/hosts/firewall/simplewall/adguard/unattend/playbook/watchdog</code></p>';
  $('#plan').innerHTML = html;
}

async function runAudit(){
  const target = $('#target').value;
  const profile = $('#profile').value;
  const r = await api(`/api/audit?mode=${target}&profile=${profile}`);
  let html = `<div class="card"><b>${esc(r.target)}</b> · profil ${esc(r.profile)}<br>
  <b>Skor: <span class="${r.score>=70?'pass':(r.score>=40?'warn':'fail')}">${r.score}/100</span></b>
  · geçti ${r.passed} · KALDI <span class="fail">${r.failed}</span> · uyarı ${r.warned}
  <div class="bar"><div style="width:${r.score}%"></div></div></div>`;
  if (r.fingerprints && r.fingerprints.length)
    html += '<div class="card"><b>Editli ISO parmak izleri:</b> ' +
      r.fingerprints.map(f=>`<span class="pill p">${esc(f.distro)} (${esc(f.confidence)})</span>`).join(' ') + '</div>';
  if (r.connections && r.connections.length){
    html += '<div class="card"><b>svchost ağ atfı (senin gözlemin — otomatik çözüm):</b><table>' +
      '<tr><th>Süreç</th><th>Uzak</th><th>Suçlu servis</th><th>Teşhis</th></tr>' +
      r.connections.map(c=>`<tr><td>${esc(c.process)}</td><td>${esc(c.remote)}</td>
      <td class="warn">${esc(c.services||'—')}</td><td>${esc(c.attribution)}</td></tr>`).join('') +
      '</table></div>';
  }
  const fails = r.checks.filter(c=>c.status==='fail');
  html += `<div class="card"><details><summary>Açık kalan ${fails.length} kalem (tümü için rapor dosyasına bak)</summary><table>` +
    fails.slice(0,40).map(c=>`<tr><td>${esc(c.module)}</td><td>${esc(c.id)}</td>
    <td class="fail">${esc(c.detail)}</td></tr>`).join('') + '</table></details></div>';
  $('#audit-result').innerHTML = html;
  SESSION.push({what:`Denetim: ${r.target} → skor ${r.score}/100`, detail:
    `${r.passed} geçti, ${r.failed} kaldı, ${r.warned} uyarı · profil ${r.profile}`});
  renderSession();
}

async function genWatchdog(){
  const r = await api('/api/gen/watchdog');
  $('#watchdog').innerHTML = `<p class="pass">✓ üretildi: <code>IWX-Watchdog.ps1</code> (${r.bytes} bayt)</p>
  <details><summary>Betiği gör</summary><pre>${esc(r.preview)}</pre></details>`;
  SESSION.push({what:'IWX-Watchdog.ps1 (update geri açılma bekçisi)', detail:
    'Her 5 dk servisleri denetler; geri açılanı kapatır + ACL yeniler'});
  renderSession();
}

function renderSession(){
  $('#done').innerHTML = SESSION.length === 0 ? 'Henüz bir şey üretilmedi.' :
    '<table><tr><th>Ne</th><th>Detay</th></tr>' +
    SESSION.map(s=>`<tr><td><b>${esc(s.what)}</b></td><td class="muted">${esc(s.detail)}</td></tr>`).join('') +
    '</table>';
}

document.querySelectorAll('nav button').forEach(b=>{
  b.onclick = ()=>{
    document.querySelectorAll('nav button').forEach(x=>x.classList.remove('active'));
    document.querySelectorAll('section').forEach(x=>x.classList.remove('show'));
    b.classList.add('active');
    $('#tab-' + b.dataset.tab).classList.add('show');
  };
});
init();
</script>
</body>
</html>
)IWXHTML";
}}  // namespace iwx::gui
