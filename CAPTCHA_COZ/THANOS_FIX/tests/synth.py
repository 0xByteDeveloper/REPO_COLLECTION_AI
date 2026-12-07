"""Synthetic captcha generators for testing (no network needed).

Each generator draws a challenge the way real sites do, so the tests
prove the solvers actually work end-to-end.
"""
from __future__ import annotations

import io
import math
import random


def _new(w, h, mode="RGB"):
    from PIL import Image, ImageDraw
    img = Image.new(mode, (w, h), (255, 255, 255, 255) if mode == "RGBA" else (255, 255, 255))
    return img, ImageDraw.Draw(img)


def _font(size: int = 32):
    from PIL import ImageFont
    for path in (
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf",
        "/usr/share/fonts/truetype/freefont/FreeSansBold.ttf",
    ):
        try:
            return ImageFont.truetype(path, size)
        except Exception:
            continue
    return ImageFont.load_default()


def text_captcha(text: str = "k7Rp2", w: int = 160, h: int = 48,
                 noise: int = 120, seed: int = 42) -> bytes:
    """Warped characters + noise lines, classic text captcha."""
    from PIL import Image, ImageDraw, ImageFilter
    random.seed(seed)
    img, draw = _new(w, h)
    font = _font(30)
    for _ in range(noise):
        x, y = random.randint(0, w - 1), random.randint(0, h - 1)
        draw.point((x, y), fill=(random.randint(0, 200),) * 3)
    for _ in range(2):
        draw.line([(0, random.randint(0, h)), (w, random.randint(0, h))],
                  fill=(170, 170, 170), width=1)
    for i, ch in enumerate(text):
        x = 8 + i * (w - 16) // max(1, len(text))
        y = random.randint(2, max(3, h - 36))
        draw.text((x, y), ch, fill=(0, 0, 0), font=font)
    img = img.filter(ImageFilter.GaussianBlur(0.3))
    buf = io.BytesIO()
    img.save(buf, format="PNG")
    return buf.getvalue()


def math_captcha(a: int = 7, b: int = 5, op: str = "+", w: int = 130,
                 h: int = 48, seed: int = 7) -> bytes:
    expr = f"{a}{op}{b}=" if op != "x" else f"{a}x{b}="
    return text_captcha(expr, w=w, h=h, noise=60, seed=seed)


def slider_captcha(gap_x: int = 143, w: int = 320, h: int = 160,
                   seed: int = 3) -> dict:
    """Background with a jigsaw notch at gap_x + matching piece image.

    Real sliders cut the piece from the SAME photographic background, so
    we do too. Background texture is a NON-periodic smooth random field
    (like a photo), so template matching has a unique answer.
    """
    import numpy as np
    from PIL import Image, ImageDraw
    rng = np.random.default_rng(seed)
    # smooth aperiodic texture: cumsum noise + blur = photo-ish clouds
    field = rng.random((h, w)) * 40
    field = cv2_blur(field.astype("float32"), k=17)
    field = np.stack([field + (rng.random((h, w)) * 0 + 30),          # R
                      field * 0.8 + 60,                                # G
                      255 - field], axis=-1).clip(0, 255).astype("uint8")
    bg_arr = field

    piece_w, piece_h = 48, 48
    py = (h - piece_h) // 2
    # piece cut from the LEFT side of the background (rest position)
    piece = bg_arr[py:py + piece_h, 0:piece_w].copy()
    bg = Image.fromarray(bg_arr)
    draw = ImageDraw.Draw(bg)
    # carve the notch at gap_x (target position)
    draw.rounded_rectangle([gap_x, py, gap_x + piece_w, py + piece_h],
                           radius=10, fill=(20, 20, 20))
    # piece with alpha margins (like real slider piece images) and an
    # alpha-edged cutout border so Canny sees the piece silhouette
    piece_img = Image.fromarray(piece).convert("RGBA")
    piece_full = Image.new("RGBA", (piece_w + 20, piece_h + 20), (0, 0, 0, 0))
    piece_full.paste(piece_img, (10, 10))
    # darken the piece border 1px (real pieces carry an outline)
    parr = np.asarray(piece_full).copy()
    parr[10, 10:10 + piece_w, :3] = 30
    parr[10 + piece_h - 1, 10:10 + piece_w, :3] = 30
    parr[10:10 + piece_h, 10, :3] = 30
    parr[10:10 + piece_h, 10 + piece_w - 1, :3] = 30
    piece_full = Image.fromarray(parr)

    bg_buf, piece_buf = io.BytesIO(), io.BytesIO()
    bg.save(bg_buf, format="PNG")
    piece_full.save(piece_buf, format="PNG")
    return {"bg": bg_buf.getvalue(), "piece": piece_buf.getvalue(),
            "truth": gap_x}


def cv2_blur(arr, k: int = 17):
    """Box blur via PIL (no cv dependency in synth)."""
    import numpy as np
    from PIL import Image, ImageFilter
    return np.asarray(Image.fromarray(arr.astype("uint8"), mode="L")
                      .filter(ImageFilter.GaussianBlur(k // 2))
                      .convert("L")).astype("float32")


def slider_pair(gap_x: int = 130, w: int = 300, h: int = 120,
                seed: int = 5) -> dict:
    """Two-frame slider: filled background + same background with gap."""
    import numpy as np
    rng = np.random.default_rng(seed)
    base = np.stack([
        cv2_blur(rng.random((h, w)) * 60 + 40, k=21),
        cv2_blur(rng.random((h, w)) * 60 + 100, k=21),
        cv2_blur(rng.random((h, w)) * 60 + 180, k=21),
    ], axis=-1).astype("uint8")
    gapped = base.copy()
    # strong dark notch: big absdiff signal for comparison, hard vertical
    # edges for the gradient detector
    gapped[h // 2 - 24:h // 2 + 24, gap_x:gap_x + 44] = 10
    from PIL import Image
    b1, b2 = io.BytesIO(), io.BytesIO()
    Image.fromarray(base).save(b1, format="PNG")
    Image.fromarray(gapped).save(b2, format="PNG")
    return {"filled": b1.getvalue(), "gapped": b2.getvalue(), "truth": gap_x}


def rotate_captcha(angle_deg: float = 47.0, size: int = 200,
                   seed: int = 11) -> dict:
    """Photo-like scene (bright sky up, dark ground down, horizontal
    bands) rotated by angle — like real rotate-captcha photos."""
    import numpy as np
    from PIL import Image
    rng = np.random.default_rng(seed)
    scene = np.zeros((size, size, 3), "uint8")
    # sky gradient (bright at top) above a dark ground
    for y in range(size):
        t = y / size
        if y < size // 2:
            v = int(120 + 100 * (1 - t * 2))          # bright -> mid
            scene[y, :, :] = [v, v + 20, 255]
        else:
            v = int(60 + 40 * (t - 0.5) * 2)          # dark ground
            scene[y, :, :] = [v, v + 10, v + 20]
    # horizontal wave bands in the sky (clouds)
    for y in range(0, size // 2, 16):
        scene[y:y + 4, :, :] = [235, 240, 255]
    # a few vertical trees on the horizon for texture
    for _ in range(12):
        x = int(rng.integers(0, size - 4))
        scene[size // 2 - 20:size // 2 + 4, x:x + 3, :] = [25, 60, 25]
    img = Image.fromarray(scene).rotate(angle_deg, resample=3)
    buf = io.BytesIO()
    img.save(buf, format="PNG")
    return {"image": buf.getvalue(), "truth": angle_deg % 360}


def aws_waf_pow(difficulty: int = 10, seed: int = 1) -> dict:
    """A realistic AWS WAF sha256 PoW challenge."""
    import hashlib
    random.seed(seed)
    challenge_input = "".join(random.choices("abcdef0123456789", k=32))
    checksum = "".join(random.choices("abcdef0123456789", k=32))
    # find a truthful nonce so the challenge is solvable
    nonce = 0
    combined = (challenge_input + checksum).encode()
    while True:
        d = hashlib.sha256(combined + str(nonce).encode()).digest()
        if d[0] == 0 and d[1] < 2 ** (8 - (difficulty - 8)):  # ~difficulty bits
            break
        nonce += 1
    return {"challenge_type": "proof_of_work_2.29123232",
            "challenge_input": challenge_input, "checksum": checksum,
            "difficulty": str(difficulty), "version": "2.29123232"}


def altcha_challenge(maxnumber: int = 5000, complexity: int = 5) -> dict:
    """Real ALTCHA v1 challenge: hash(salt + str(n)) == challenge."""
    import base64
    import hashlib
    import hmac as hmac_mod
    import json
    import secrets
    salt = secrets.token_hex(12) + "&"          # ALTCHA salts end with &
    number = secrets.randbelow(maxnumber)        # the secret answer
    challenge = hashlib.sha256(f"{salt}{number}".encode()).hexdigest()
    signature = hmac_mod.new(b"test-key", challenge.encode(),
                             hashlib.sha256).hexdigest()
    payload = {"algorithm": "SHA-256", "challenge": challenge,
               "maxnumber": maxnumber, "salt": salt, "signature": signature}
    return {"b64": base64.b64encode(json.dumps(payload).encode()).decode(),
            "truth": number}
