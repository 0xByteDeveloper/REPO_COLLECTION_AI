"""Browser test: prove the stealth layer + a local slider-captcha page
solved end-to-end inside a real browser.

Runs a small HTML slider captcha served from disk, drags the piece with
the human_trajectory generator, and asserts the page registered success.
No external network needed.
"""
import asyncio
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

PAGE = """<!DOCTYPE html>
<html><head><meta charset="utf-8"><style>
 body{font-family:sans-serif;background:#111;color:#eee;display:flex;
      flex-direction:column;align-items:center;padding-top:40px}
 #bg{position:relative;width:320px;height:160px;background:#333}
 #piece{position:absolute;left:0;top:56px;width:48px;height:48px;
        background:linear-gradient(135deg,#4aa,#268);cursor:grab}
 #gap{position:absolute;left:%dpx;top:56px;width:48px;height:48px;
      background:#000;border:2px dashed #888}
 #track{width:320px;height:40px;background:#222;margin-top:16px;
        position:relative}
 #knob{position:absolute;left:0;top:0;width:40px;height:40px;background:#4aa}
 #msg{margin-top:12px}
</style></head><body>
<div id="bg"><div id="gap"></div><div id="piece"></div></div>
<div id="track"><div id="knob"></div></div>
<p id="msg">drag the knob</p>
<script>
const GAP = %d;
const piece = document.getElementById('piece');
const knob = document.getElementById('knob');
const msg = document.getElementById('msg');
let dragging = false;
knob.addEventListener('mousedown', e => { dragging = true; });
window.addEventListener('mouseup', e => {
  if (!dragging) return; dragging = false;
  const left = parseInt(knob.style.left || '0', 10);
  piece.style.left = left + 'px';
  // accept within 6px
  if (Math.abs(left - GAP) <= 6) {
    msg.textContent = 'SOLVED at ' + left + ' (gap ' + GAP + ')';
    msg.dataset.solved = '1';
  } else {
    msg.textContent = 'FAILED at ' + left + ' (gap ' + GAP + ')';
  }
});
window.addEventListener('mousemove', e => {
  if (!dragging) return;
  const track = document.getElementById('track').getBoundingClientRect();
  const x = Math.max(0, Math.min(280, e.clientX - track.left - 20));
  knob.style.left = x + 'px';
});
</script></body></html>"""


async def main(gap_x: int = 143) -> bool:
    from thanos_fix.browser.stealth import StealthBrowser
    from thanos_fix.solve.slider import human_trajectory

    html = PAGE % (gap_x, gap_x)
    path = "/tmp/thanos_slider_test.html"
    with open(path, "w") as f:
        f.write(html)

    async with StealthBrowser(headless=True) as b:
        page = await b.context.new_page()
        await page.goto("file://" + path)

        # solve the gap the same way the widget exposes it: gap box left
        gap_left = await page.evaluate(
            "() => parseInt(getComputedStyle(document.getElementById('gap')).left)")
        # piece must travel gap_left px from its rest position at 0
        traj = human_trajectory(gap_left, duration_ms=700)

        knob = await page.query_selector("#knob")
        box = await knob.bounding_box()
        cx, cy = box["x"] + 20, box["y"] + 20
        await page.mouse.move(cx, cy)
        await page.mouse.down()
        for dx, dy, dt in traj:
            cx += dx
            await page.mouse.move(cx, cy + dy * 0.3)
            await asyncio.sleep(dt / 1000.0)
        await page.mouse.up()

        await page.wait_for_timeout(300)
        solved = await page.evaluate(
            "() => document.getElementById('msg').dataset.solved || "
            "document.getElementById('msg').textContent")
        print(f"[browser] gap={gap_x} final={cx - 20:.0f} result: {solved}")
        return str(solved).startswith("1") or "SOLVED" in str(solved)


if __name__ == "__main__":
    ok = asyncio.run(main())
    print("[browser] PASS" if ok else "[browser] FAIL")
    sys.exit(0 if ok else 1)
