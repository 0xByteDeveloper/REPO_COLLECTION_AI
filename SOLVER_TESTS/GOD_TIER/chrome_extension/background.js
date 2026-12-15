// recaptcha-merge — background service worker
// Chrome eklentisi otomatik bağlanır: ws://127.0.0.1:8765/ws/ext
// MV3 service worker: WS bağlantısı + mesaj yönlendirme.

const SERVER_WS = "ws://127.0.0.1:8765/ws/ext";
const RECONNECT_MS = 3000;
let ws = null;
let wsTimer = null;
let lastStatus = { connected: false, solves: 0, engines: [], lastTranscript: null };

// ---- sunucu bağlantısı ---------------------------------------------------

function connect() {
  if (ws && (ws.readyState === 0 || ws.readyState === 1)) return; // açık/açılıyor
  try {
    ws = new WebSocket(SERVER_WS);
  } catch (e) {
    scheduleReconnect();
    return;
  }
  ws.onopen = () => {
    lastStatus.connected = true;
    broadcast("status", lastStatus);
    ws.send(JSON.stringify({ type: "hello", ext: "recaptcha-merge", version: "1.0" }));
  };
  ws.onclose = () => {
    lastStatus.connected = false;
    broadcast("status", lastStatus);
    scheduleReconnect();
  };
  ws.onerror = () => { /* onclose gelir */ };
  ws.onmessage = (ev) => {
    let msg;
    try { msg = JSON.parse(ev.data); } catch { return; }
    if (msg.type === "hello_ack") {
      lastStatus.engines = msg.engines || [];
    } else if (msg.type === "transcript") {
      lastStatus.solves += 1;
      lastStatus.lastTranscript = msg.normalized;
      broadcast("transcript", msg);
    } else if (msg.type === "image_solution") {
      lastStatus.imageSolves = (lastStatus.imageSolves || 0) + 1;
      lastStatus.lastPred = msg.pred;
      broadcast("image_solution", msg);
    } else if (msg.type === "error") {
      broadcast("solve_error", msg);
    }
    broadcast("status", lastStatus);
  };
}

function scheduleReconnect() {
  clearTimeout(wsTimer);
  wsTimer = setTimeout(connect, RECONNECT_MS);
}

function send(obj) {
  if (ws && ws.readyState === 1) {
    ws.send(JSON.stringify(obj));
    return true;
  }
  return false;
}

// ---- mesaj taksimi (content ↔ background ↔ sunucu) ------------------------

function broadcast(kind, payload) {
  chrome.runtime.sendMessage({ kind, payload }).catch(() => {});
}

chrome.runtime.onMessage.addListener((msg, sender, sendResponse) => {
  // content.js → sunucuya (audio b64 çözme isteği)
  if (msg.kind === "audio_b64") {
    send({
      type: "audio_b64",
      mp3_b64: msg.mp3_b64,
      language: msg.language || "en",
      engine: msg.engine || null,
    });
    return false;
  }
  // content.js → sunucuya (görüntü captcha çözme isteği — GOD v3 motoru)
  if (msg.kind === "image_b64") {
    send({
      type: "image_b64",
      png_b64: msg.png_b64,
      engine: msg.engine || "general",
    });
    return false;
  }
  if (msg.kind === "get_status") {
    sendResponse(lastStatus);
    return false;
  }
  if (msg.kind === "solve_now") {
    // popup'tan "bu sekmede çöz" tetiklemesi
    chrome.tabs.sendMessage(msg.tabId, { kind: "solve_page" }).catch(() => {});
    return false;
  }
  return false;
});

// ---- ömür boyu ----------------------------------------------------------

// MV3 service worker'ı boşta öldürür; alarm ile canlı tut
chrome.alarms?.create?.("keepalive", { periodInMinutes: 0.4 });
chrome.alarms?.onAlarm?.addListener?.(() => connect());

connect();
