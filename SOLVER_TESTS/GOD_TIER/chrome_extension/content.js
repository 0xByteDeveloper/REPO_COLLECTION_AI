// recaptcha-merge — content script
// Sayfadaki reCAPTCHA v2'yi sürer: checkbox → audio → MP3'ü tarayıcı-içi
// fetch ile al (daoischain tekniği) → background üzerinden sunucuya yolla →
// transkript gelince gir + doğrula.
// all_frames: true — recaptcha iframe'lerinin içinde de çalışır.

let solving = false;

const log = (...a) => console.debug("[rc-merge]", ...a);

// ---- transkript bekleme (background broadcast'i) ---------------------------

chrome.runtime.onMessage.addListener((msg) => {
  if (msg.kind === "transcript" && msg.payload && pendingResolve) {
    const r = pendingResolve;
    pendingResolve = null;
    r(msg.payload);
  }
  if (msg.kind === "image_solution" && msg.payload && pendingImageResolve) {
    const r = pendingImageResolve;
    pendingImageResolve = null;
    r(msg.payload);
  }
  if (msg.kind === "solve_page") {
    solveOnPage().catch((e) => log("hata:", e));
  }
  if (msg.kind === "solve_image_now") {
    solveVisibleImageCaptcha().catch((e) => log("img hata:", e));
  }
});

let pendingResolve = null;
let pendingImageResolve = null;

// Sayfadaki ilk <img> captcha'yı çöz (kullanıcı tetiklemesi; GOD v3 motoru).
// Dönüş: {pred, engine, ms}. Basit ve genel: sayfada captcha img'si varsa
// onu baz64 PNG'ye çevirip sunucuya yollar.
async function solveVisibleImageCaptcha() {
  // candidates: küçük img'ler (captcha'lar genelde <300px)
  const imgs = [...document.querySelectorAll("img")].filter(
    (i) => i.naturalWidth > 40 && i.naturalWidth < 400 && i.complete
  );
  if (!imgs.length) return { found: false, why: "img_yok" };
  const img = imgs[0];
  const pngB64 = await imgToPngB64(img);
  const ans = await requestImageTranscript(pngB64);
  return { found: true, pred: ans.pred, engine: ans.engine, ms: ans.ms };
}

function requestImageTranscript(pngB64) {
  return new Promise((resolve, reject) => {
    pendingImageResolve = resolve;
    chrome.runtime.sendMessage(
      { kind: "image_b64", png_b64: pngB64, engine: "general" }
    ).catch(() => {});
    setTimeout(() => {
      if (pendingImageResolve === resolve) {
        pendingImageResolve = null;
        reject(new Error("sunucu zaman aşımı (görüntü)"));
      }
    }, 30000);
  });
}

async function imgToPngB64(img) {
  const c = document.createElement("canvas");
  c.width = img.naturalWidth;
  c.height = img.naturalHeight;
  c.getContext("2d").drawImage(img, 0, 0);
  const dataUrl = c.toDataURL("image/png");
  return dataUrl.split(",")[1];
}

function requestTranscript(mp3B64) {
  return new Promise((resolve, reject) => {
    pendingResolve = resolve;
    chrome.runtime.sendMessage(
      { kind: "audio_b64", mp3_b64: mp3B64, language: "en" }
    ).catch(() => {});
    setTimeout(() => {
      if (pendingResolve === resolve) {
        pendingResolve = null;
        reject(new Error("sunucu zaman aşımı (transkript gelmedi)"));
      }
    }, 60000);
  });
}

// ---- reCAPTCHA sürüşü -----------------------------------------------------

function findRecaptchaFrames(doc) {
  return [...doc.querySelectorAll('iframe[title="reCAPTCHA"]')];
}

function findChallengeFrame(doc) {
  return [...doc.querySelectorAll('iframe')].find((f) =>
    /recaptcha\/api2\/bframe|recaptcha\/enterprise\/bframe/.test(f.src || ""));
}

function withinFrame(iframe) {
  try { return iframe.contentDocument; } catch { return null; }
}

async function waitFrameDoc(iframe, timeout = 8000) {
  const t0 = Date.now();
  while (Date.now() - t0 < timeout) {
    const d = withinFrame(iframe);
    if (d && d.querySelector("#recaptcha-anchor, #recaptcha-audio-button")) return d;
    await sleep(200);
  }
  return null;
}

const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

async function solveOnPage(maxAttempts = 3) {
  if (solving) return { skipped: true, why: "already_solving" };
  solving = true;
  const t0 = Date.now();
  try {
    const doc = document;
    // 1) checkbox
    const anchorFrames = findRecaptchaFrames(doc);
    if (!anchorFrames.length) return { success: false, why: "recaptcha_yok" };
    const anchorDoc = (await waitFrameDoc(anchorFrames[0])) || anchorFrames[0].contentDocument;
    if (!anchorDoc) return { success: false, why: "anchor_frame" };
    anchorDoc.querySelector(".rc-anchor-content, #recaptcha-anchor")?.click();
    await sleep(1600);

    if (isSolved(anchorDoc)) return { success: true, t: Date.now() - t0, no: "click" };

    // 2) bframe'de audio'ya geç
    const bframe = findChallengeFrame(doc);
    if (!bframe) return { success: false, why: "bframe_yok" };
    const bDoc = await waitFrameDoc(bframe);
    if (!bDoc) return { success: false, why: "bframe_doc" };
    const audioBtn = bDoc.querySelector("#recaptcha-audio-button");
    if (!audioBtn) return { success: false, why: "audio_btn_yok" };
    audioBtn.click();
    await sleep(2500);

    // 3) challenge döngüsü: MP3 al → sunucuya yolla → transkripti gir
    let lastTranscript = null;
    for (let i = 0; i < maxAttempts; i++) {
      const audioEl = await waitFor(bDoc, "#audio-source", 10000);
      if (!audioEl) {
        return { success: false, why: "audio_source_yok", detected: isDetected(bDoc) };
      }
      const mp3B64 = await browserFetchB64(audioEl.src);
      const t = await requestTranscript(mp3B64);
      lastTranscript = t.normalized || t.text;
      log(`deneme ${i + 1}: sunucu (${t.engine}) → ${lastTranscript!r}`);

      const input = await waitFor(bDoc, "#audio-response", 5000);
      input.value = "";
      for (const ch of lastTranscript) {
        input.value += ch;
        input.dispatchEvent(new KeyboardEvent("keydown", { key: ch, bubbles: true }));
        await sleep(30 + Math.random() * 40);
      }
      input.dispatchEvent(new KeyboardEvent("keyup", { bubbles: true }));
      bDoc.querySelector("#recaptcha-verify-button")?.click();
      await sleep(2200);

      if (isSolved(anchorDoc)) {
        return { success: true, transcript: lastTranscript, engine: t.engine, ms: Date.now() - t0 };
      }
      if (isDetected(bDoc)) {
        return { success: false, why: "duvar", transcript: lastTranscript };
      }
      await sleep(800);
    }
    return { success: false, transcript: lastTranscript, why: "bitti" };
  } finally {
    solving = false;
  }
}

function isSolved(anchorDoc) {
  try {
    return !!anchorDoc.querySelector(".recaptcha-checkbox-checkmark[style*='display']");
  } catch { return false; }
}

function isDetected(bDoc) {
  try { return bDoc.body.innerText.includes("Try again later"); } catch { return false; }
}

async function waitFor(doc, sel, timeout) {
  const t0 = Date.now();
  while (Date.now() - t0 < timeout) {
    const el = doc.querySelector(sel);
    if (el) return el;
    await sleep(200);
  }
  return null;
}

// ---- daoischain tekniği: tarayıcı-içi fetch (credentials dahil) ------------

async function browserFetchB64(url) {
  const r = await fetch(url, { credentials: "include" });
  if (!r.ok) throw new Error(`fetch ${r.status}`);
  const buf = await r.arrayBuffer();
  const bytes = new Uint8Array(buf);
  let bin = "";
  const CHUNK = 0x8000;
  for (let i = 0; i < bytes.length; i += CHUNK) {
    bin += String.fromCharCode.apply(null, bytes.subarray(i, i + CHUNK));
  }
  return btoa(bin);
}
