// recaptcha-merge — popup
chrome.runtime.sendMessage({ kind: "get_status" }).then((s) => {
  if (!s) return;
  render(s);
});

document.getElementById("solve").addEventListener("click", async () => {
  const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
  if (!tab?.id) return;
  const result = await chrome.tabs.sendMessage(tab.id, { kind: "solve_page" }).catch(() => null);
  document.getElementById("result").textContent = result
    ? (result.success
        ? `✅ ÇÖZÜLDÜ (${result.ms} ms, motor: ${result.engine || "—"})`
        : `❌ ${result.why || "başarısız"}${result.transcript ? ` — transkript: ${result.transcript}` : ""}`)
    : "Bu sekmede content script yok (sayfayı yenileyip tekrar deneyin).";
});

// Görüntü captcha'yı GOD v3 motoruyla çöz (ilk img)
document.getElementById("solveImg")?.addEventListener("click", async () => {
  const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
  if (!tab?.id) return;
  const result = await chrome.tabs.sendMessage(tab.id, { kind: "solve_image_now" }).catch(() => null);
  document.getElementById("result").textContent = result
    ? (result.found
        ? `🖼 pred: ${result.pred} (${result.engine}, ${result.ms} ms)`
        : `❌ ${result.why}`)
    : "Bu sekmede content script yok (sayfayı yenileyip tekrar deneyin).";
});

chrome.runtime.onMessage.addListener((msg) => {
  if (msg.kind === "status") render(msg.payload);
  if (msg.kind === "transcript") {
    document.getElementById("result").textContent =
      `transkript: ${msg.payload.normalized} (${msg.payload.engine}, ${msg.payload.elapsed_ms} ms)`;
  }
  if (msg.kind === "solve_error") {
    document.getElementById("result").textContent = `hata: ${msg.payload.detail || "?"}`;
  }
});

document.getElementById("solve").addEventListener("click", async () => {
  const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
  if (!tab?.id) return;
  const result = await chrome.tabs.sendMessage(tab.id, { kind: "solve_page" }).catch(() => null);
  document.getElementById("result").textContent = result
    ? (result.success
        ? `✅ ÇÖZÜLDÜ (${result.ms} ms, motor: ${result.engine || "—"})`
        : `❌ ${result.why || "başarısız"}${result.transcript ? ` — transkript: ${result.transcript}` : ""}`)
    : "Bu sekmede content script yok (sayfayı yenileyip tekrar deneyin).";
});

// Görüntü captcha'yı GOD v3 motoruyla çöz (ilk img)
document.getElementById("solveImg")?.addEventListener("click", async () => {
  const [tab] = await chrome.tabs.query({ active: true, currentWindow: true });
  if (!tab?.id) return;
  const result = await chrome.tabs.sendMessage(tab.id, { kind: "solve_image_now" }).catch(() => null);
  document.getElementById("result").textContent = result
    ? (result.found
        ? `🖼 pred: ${result.pred} (${result.engine}, ${result.ms} ms)`
        : `❌ ${result.why}`)
    : "Bu sekmede content script yok (sayfayı yenileyip tekrar deneyin).";
});
