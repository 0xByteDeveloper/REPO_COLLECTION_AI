#!/usr/bin/env python3
"""GOD MOD SSS TIER — continuous 1M-repo harvester for THANOS_FIX.

Streaming pipeline (no disk extraction):
  tarball -> in-memory tar members -> line scan -> evidence rows
  -> sqlite KB. Repos are NEVER written to disk; state is a jsonl log.

Queue order (priority bands):
  A: starred repos (s >= 1), highest stars first
  B: 0-star repos with description/topic hits (likely real code)
  C: everything else (forks/spam tail), name-hash interleaved for fairness

Dedup: per-repo member-content fingerprints; identical forks collapse
to one scan (evidence count notes the duplicate weight).

Evidence row: (repo, band, signal, detail, weight)
"""
import concurrent.futures as cf
import fcntl
import gzip
import io
import json
import os
import queue
import re
import sqlite3
import sys
import tarfile
import threading
import time
import urllib.request
import urllib.error

ROOT = "/home/z/my-project"
THANOS = f"{ROOT}/captcha_data/thanos"
HARVEST = f"{THANOS}/harvest"
CORPUS = f"{ROOT}/captcha_data/repos_universe.jsonl"
TOP100K = f"{ROOT}/captcha_data/repos_top100k.jsonl"
LOCK = f"{HARVEST}/harvester.lock"
STATE = f"{HARVEST}/progress.json"
KB_DB = f"{HARVEST}/kb.sqlite"

os.makedirs(HARVEST, exist_ok=True)

# --------------------------------------------------------------------------
# signal catalogue — 8 categories; each yields evidence into the KB
# (marker = exact string for detector building, regex = scan pattern)
# --------------------------------------------------------------------------
SIGNALS = [
    # family/dom markers for the detector KB
    ("fam", "ddddocr", r"\bddddocr\b|DdddOcr"),
    ("fam", "captcha_trainer", r"captcha[-_]trainer"),
    ("fam", "tesseract", r"pytesseract|tesseract"),
    ("fam", "easyocr", r"easyocr"),
    ("fam", "paddleocr", r"paddleocr"),
    ("fam", "muggle_ocr", r"muggle[-_]ocr|muggle_ocr"),
    ("fam", "cnocr", r"\bcnocr\b"),
    ("fam", "onnxruntime", r"onnxruntime"),
    ("fam", "opencv", r"cv2|opencv"),
    ("fam", "rotatenet", r"RotNet|rotate[-_]captcha"),
    ("fam", "dddd_det", r"dddd_det|DdddDet"),
    ("fam", "geetest", r"geetest|gee[-_]test|极验"),
    ("fam", "arkose", r"arkose|funcaptcha"),
    ("fam", "datadome", r"datadome"),
    ("fam", "perimeterx", r"perimeterx|_pxhd|human[-_]security"),
    ("fam", "incapsula", r"incapsula|visid_incap"),
    ("fam", "kasada", r"kasada|kpsdk"),
    ("fam", "awswaf", r"awswaf|aws-waf"),
    ("fam", "cloudflare_turnstile", r"turnstile|challenges\.cloudflare"),
    ("fam", "hcaptcha", r"hcaptcha|h-captcha"),
    ("fam", "recaptcha", r"recaptcha|g-recaptcha"),
    ("fam", "mtcaptcha", r"mtcaptcha"),
    ("fam", "friendly_captcha", r"friendly[-_ ]captcha|friendlycaptcha"),
    ("fam", "keycaptcha", r"keycaptcha"),
    ("fam", "altcha", r"altcha"),
    ("fam", "slider_captcha", r"slider[-_ ]?captcha|jigsaw|滑块"),
    ("fam", "click_captcha", r"点选|click[-_ ]captcha|文字点选"),
    ("fam", "rotate_captcha", r"旋转验证码|rotate[-_ ]captcha"),
    ("fam", "audio_captcha", r"语音验证码|audio[-_ ]captcha"),
    ("fam", "math_captcha", r"计算验证码|math[-_ ]captcha"),
    ("fam", "chinese_ocr", r"中文验证码|汉字验证码"),
    # --- GOD MOD v2 deep-pass additions: more engines, families, bypass tech
    ("fam", "rapidocr", r"rapidocr"),
    ("fam", "manga_ocr", r"manga[-_]ocr"),
    ("fam", "tr_ocr", r"trocr|TrOCR"),
    ("fam", "paddle_det", r"paddle[-_]det|PaddleDet"),
    ("fam", "craft_text", r"CRAFTTextDetector|craft[-_]text"),
    ("fam", "dbnet", r"DBNet|dbnet"),
    ("fam", "yolo_det", r"yolo[1-9]?[v]?\d?|YOLO"),
    ("fam", "torch", r"import torch|from torch"),
    ("fam", "tensorflow", r"import tensorflow|from tensorflow"),
    ("fam", "transformers", r"from transformers|HuggingFace"),
    ("fam", "fastapi_service", r"fastapi|uvicorn"),
    ("fam", "flask_service", r"from flask|Flask\("),
    ("fam", "captcha_generator", r"captcha[-_ ]?generator|captchaGenerator|captcha/gen"),
    ("fam", "svg_captcha", r"svg[-_]captcha|svgCaptcha"),
    ("fam", "gif_captcha", r"gif[-_]captcha|gifCaptcha"),
    ("fam", "canvas_captcha", r"canvas[-_ ]captcha"),
    ("fam", "express_captcha", r"egg[-_]captcha|ccap|svg[-_]captcha"),
    ("fam", "recaptcha_v3", r"recaptcha/enterprise|grecaptcha\.execute|action=verify"),
    ("fam", "geetest_v4", r"geetest[-_]?v4|gee4captcha|gt4"),
    ("fam", "hcaptcha_enterprise", r"hcaptcha\.com/checksiteconfig|rqdata"),
    ("fam", "cloudflare_challenge", r"cf[-_]challenge|challenge[-_]platform|__cf_chl"),
    ("fam", "imperva", r"imperva|r3f|dxsecurity"),
    ("fam", "shape_security", r"shapesecurity|shape[-_]security"),
    ("fam", "akamai_bmp", r"akamai|_abck|bmak"),
    ("fam", "radware", r"radware|cloudwrk"),
    ("fam", "shield_square", r"shieldsquare|sqscript"),
    ("fam", "distil", r"distil[-_]networks|distil"),
    ("fam", "yundun", r"aliyun.*waf|yundun|云盾"),
    ("fam", "yidun", r"yidun|易盾|netease.*captcha"),
    ("fam", "vaptcha", r"vaptcha"),
    ("fam", "dingxiang", r"dingxiang|顶象|captcha.*dingxiang"),
    ("fam", "tongdun", r"tongdun|同盾"),
    ("fam", "geetest_gt", r"gt\.js|initGeetest"),
    ("fam", "rcaptcha", r"recaptcha\.net"),
    ("fam", "text_captcha_gen", r"captcha\.text|textcaptcha|wavemotion"),
    # solver providers
    ("prov", "twocaptcha", r"2captcha|rucaptcha"),
    ("prov", "anticaptcha", r"anticaptcha"),
    ("prov", "capmonster", r"capmonster"),
    ("prov", "capsolver", r"capsolver"),
    ("prov", "yescaptcha", r"yescaptcha"),
    ("prov", "nopecha", r"nopecha"),
    ("prov", "ezcaptcha", r"ez[-_]?captcha"),
    ("prov", "deathbycaptcha", r"deathbycaptcha"),
    ("prov", "endpoints", r"/in\.php\?key=|createTask|getTaskResult"),
    # algorithm fingerprints (technique KB)
    ("tech", "template_match", r"matchTemplate"),
    ("tech", "absdiff", r"cv2\.absdiff|ImageChops\.difference"),
    ("tech", "canny", r"cv2\.Canny"),
    ("tech", "sobel", r"cv2\.Sobel"),
    ("tech", "ssim", r"structural_similarity|compare_ssim|skimage"),
    ("tech", "orb", r"ORB_create|detectAndCompute"),
    ("tech", "hough", r"HoughLines"),
    ("tech", "morphology", r"morphologyEx"),
    ("tech", "contours", r"findContours"),
    ("tech", "otsu", r"THRESH_OTSU"),
    ("tech", "trajectory", r"trajectory|generateTrajectory|easing"),
    ("tech", "bezier", r"bezier"),
    ("tech", "ctc", r"CTCLoss|ctc_decode"),
    ("tech", "crnn", r"\bCRNN\b"),
    ("tech", "siamese", r"[Ss]iamese"),
    ("tech", "cnn", r"Conv2D|nn\.Conv"),
    ("tech", "pow_sha256", r"sha256.*leading|leading.*zero|difficulty"),
    ("tech", "pow_scrypt", r"scrypt"),
    ("tech", "tls_impersonate", r"curl_cffi|impersonate|tls_client|ja3"),
    ("tech", "patchright", r"patchright"),
    ("tech", "camoufox", r"camoufox"),
    ("tech", "undetected_chromedriver", r"undetected_chromedriver"),
    ("tech", "stealth_js", r"stealth\.js|puppeteer-extra-plugin-stealth"),
    ("tech", "webdriver_patch", r"navigator\.webdriver"),
    ("tech", "route_fulfill", r"route\.fulfill|page\.route"),
    ("tech", "iframe_shadow", r"shadowRoot|shadow[-_ ]dom"),
    ("tech", "proto_encode", r"protobuf|\.encode\(\)\.finish"),
    ("tech", "rsa_blob", r"RSA|pkcs1"),
    ("tech", "rc4_stream", r"\bRC4\b|ARC4"),
    # detection-side markers
    ("detect", "sitekey", r"data-sitekey|sitekey"),
    ("detect", "challenge_page", r"just a moment|attention required|challenge-platform"),
    ("detect", "cookie_wall", r"__ddg|datadome|_pxhd|visid_incap|kpsdk|cf_clearance"),
    ("detect", "header_wall", r"x-kpsdk|x-px|x-dd-benchmark|x-amzn-waf"),
    ("detect", "recaptcha_audio", r"audio\.src|https://www\.google\.com/recaptcha/api2/payload"),
    # --- GOD MOD v2 deep-pass technique additions
    ("tech", "sift", r"SIFT_create|sift\.detect"),
    ("tech", "surf", r"SURF_create|xfeatures2d"),
    ("tech", "harris", r"cornerHarris"),
    ("tech", "watershed", r"watershed"),
    ("tech", "grabcut", r"grabCut"),
    ("tech", "kmeans_seg", r"kmeans|KMEANS"),
    ("tech", "adaptive_thresh", r"adaptiveThreshold"),
    ("tech", "hough_circle", r"HoughCircles"),
    ("tech", "template_norm", r"TM_CCOEFF|TM_SQDIFF|TM_CCORR"),
    ("tech", "pyramid_scale", r"buildPyramid|pyrDown|pyrUp|image pyramid"),
    ("tech", "mnist_cnn", r"mnist|MNIST"),
    ("tech", "resnet_backbone", r"resnet|ResNet"),
    ("tech", "vit_backbone", r"vit[_\s]|VisionTransformer"),
    ("tech", "efficentnet", r"efficientnet|EfficientNet"),
    ("tech", "unet_seg", r"[Uu]-?[Nn][Ee][Tt]|segformer"),
    ("tech", "data_augment", r"albumentations|RandomAffine|ColorJitter"),
    ("tech", "gradio_demo", r"gradio"),
    ("tech", "ray_serve", r"ray\.serve|import ray"),
    ("tech", "celery_queue", r"celery|Celery"),
    ("tech", "redis_cache", r"redis|Redis"),
    ("tech", "docker_deploy", r"FROM python|docker-compose"),
    ("tech", "aiohttp_pool", r"aiohttp|ClientSession"),
    ("tech", "httpx_async", r"httpx"),
    ("tech", "ws_transport", r"websocket|WebSocket"),
    ("tech", "grpc_transport", r"grpc|grpcio"),
    ("tech", "aes_payload", r"\bAES\b|Fernet|Crypto\.Cipher"),
    ("tech", "chacha20", r"chacha20|ChaCha"),
    ("tech", "hmac_sign", r"hmac\.new|hmac\.digest"),
    ("tech", "jwt_session", r"jwt\.encode|PyJWT|jsonwebtoken"),
    ("tech", "pow_v2_sha3", r"sha3|keccak"),
    ("tech", "pow_hashcash", r"hashcash"),
    ("tech", "canvas_fingerprint", r"canvas.*fingerprint|toDataURL|getImageData"),
    ("tech", "webgl_fingerprint", r"webgl.*fp|WEBGL_debug_renderer_info|getParameter.*UNMASKED"),
    ("tech", "audio_fingerprint", r"audiocontext.*fingerprint|OfflineAudioContext"),
    ("tech", "font_fingerprint", r"fonts\.check|measureText"),
    ("tech", "mouse_biometrics", r"mousemove|movementX|clientX.*clientY"),
    ("tech", "touch_biometrics", r"touchstart|touchmove|force.*touch"),
    ("tech", "timing_biometrics", r"performance\.now|Date\.now\(\).*Date\.now"),
    ("tech", "device_fp_js", r"fingerprintjs|FingerprintJS|fp-collect"),
    ("tech", "automation_check", r"isTrusted|trusted.*event|dispatchEvent"),
    ("tech", "headless_detect", r"headless|HeadlessChrome|phantom"),
    ("tech", "proxy_rotate", r"proxy.*(pool|rotate|rotate)|socks5|socks4"),
    ("tech", "ua_rotate", r"user[-_ ]?agent.*(list|rotate|pool)|fake.*ua"),
    ("tech", "session_pool", r"cookie.*(jar|pool)|storage_state"),
    ("tech", "cdp_protocol", r"CDP|chrome.*devtools.*protocol|ws.*devtools"),
    ("tech", "har_replay", r"har.*(replay|file)|from_har"),
    ("tech", "mitm_proxy", r"mitmproxy|mitmdump"),
    ("tech", "char_rnn", r"char.*rnn|LSTM|GRU"),
    ("tech", "attention", r"MultiheadAttention|attention"),
    ("tech", "beam_decode", r"beam[_ ]?search|ctc.*beam"),
    ("tech", "bpe_tokenize", r"bpe|tokenizer"),
    ("tech", "img_denoise", r"fastNlMeansDenoising|medianBlur|GaussianBlur"),
    ("tech", "img_threshold", r"threshold\(|cv2\.threshold|THRESH_BINARY"),
    ("tech", "color_space", r"cvtColor|COLOR_BGR2|COLOR_RGB2"),
    ("tech", "resize_interp", r"cv2\.resize|INTER_CUBIC|INTER_LINEAR"),
    ("tech", "bitplane", r"bitplane|bit_plane"),
    ("tech", "lsb_extract", r"LSB|least.significant.bit"),
    ("tech", "freq_domain", r"dft|idft|fft|ifft|傅里叶"),
]

COMPILED = [(cat, name, re.compile(rx, re.I))
            for cat, name, rx in SIGNALS]

SCAN_EXT = {".py", ".js", ".ts", ".jsx", ".tsx", ".mjs", ".cjs", ".go",
            ".rs", ".java", ".kt", ".cpp", ".cc", ".c", ".h", ".hpp",
            ".cs", ".php", ".rb", ".sh", ".lua", ".swift", ".dart",
            ".vue", ".svelte", ".html", ".htm", ".md", ".txt", ".json",
            ".yml", ".yaml", ".toml", ".cfg", ".ini", ".sql", ".proto",
            # v2.2.2 (JOB Vn+1): "DESTEKLENEN HER DOSYA TÜRÜ" — coverage gaps closed
            ".m", ".mm",                     # Objective-C
            ".scala", ".clj", ".ex", ".exs", # Scala/Clojure/Elixir
            ".erl", ".hs", ".r", ".pl",      # Erlang/Haskell/R/Perl
            ".pm", ".t",                     # Perl module / Perl test
            ".groovy", ".gradle",            # Groovy / Gradle build scripts
            ".scss", ".sass", ".less", ".css",  # styles (obfuscation hides in css)
            ".xml", ".plist", ".svg",        # config/vector (SVG captchas)
            ".env", ".properties",           # env / java props (sitekeys live here)
            ".ipynb",                        # notebooks (OCR training evidence)
            ".dockerfile",                   # container recipes
            ".pug", ".ejs", ".hbs", ".njk", ".jinja", ".j2",  # templates
            ".tf", ".tfvars"}                # IaC (rare but seen)

# function/definition names — "every function" coverage
FUNC_DEF = re.compile(
    r"^(?:async\s+)?(?:def|function|fn|func)\s+([A-Za-z_][A-Za-z0-9_]*)"
    r"|^(?:export\s+)?(?:class|struct|interface|impl)\s+([A-Za-z_][A-Za-z0-9_]*)",
    re.M)

# keywords of interest inside function names (captcha-solving vocabulary)
FUNC_KEYWORDS = re.compile(
    r"captcha|ocr|slide|slider|gap|jigsaw|rotate|rotation|angle|click|target|"
    r"point|select|trajectory|track|predict|infer|recognize|detect|solve|"
    r"verify|challenge|bypass|stealth|fingerprint|impersonate|hook|patch|"
    r"evasion|anti.?detect|undetect|inject|decrypt|encrypt|pow|hashcash|"
    r"sitekey|token|score|entropy|noise|denoise|binariz|threshold|segment|"
    r"contour|template|match|feature|descriptor|keypoint|descriptor", re.I)
TEXT_MAX = 1_000_000          # v2.2: per-file scan cap (was 300K)
TARBALL_MAX = 60 * 1024 * 1024  # memory cap: 12 workers x 60MB worst case
MAX_FILES = 1500              # v2.2: per-repo file cap (was 300)

TOKEN = open(f"{ROOT}/.ghtoken").read().strip()


# --------------------------------------------------------------------------
# queue building
# --------------------------------------------------------------------------
def build_queue():
    """GOD MOD v2: top-100K (score-sorted) first, then the long tail."""
    top_set = set()
    if os.path.exists(TOP100K):
        with open(TOP100K) as f:
            for line in f:
                try:
                    top_set.add(json.loads(line)["n"])
                except json.JSONDecodeError:
                    continue
    band_a, band_b, band_c, band_d = [], [], [], []
    TOPIC_HINT = re.compile(
        r"captcha|验证码|checkcode|verify.?code|ocr|滑块|点选|arkose|geetest|"
        r"turnstile|hcaptcha|recaptcha|datadome|perimeterx|incapsula|kasada|"
        r"waf|bot|anti.?bot|scrape|爬虫", re.I)
    with open(CORPUS) as f:
        for line in f:
            try:
                r = json.loads(line)
            except json.JSONDecodeError:
                continue
            n, s = r.get("n"), r.get("s") or 0
            if not n or r.get("a"):          # archived/dead: skip entirely
                continue
            fam = r.get("fam") or ""
            # top-100K membership wins first (it embeds score+family+hints)
            if n in top_set:
                band_a.append((s, n))
            elif s >= 1 or fam:
                band_b.append((s, n))
            elif TOPIC_HINT.search(n) or TOPIC_HINT.search(r.get("d") or "") \
                    or any(TOPIC_HINT.search(t) for t in (r.get("t") or [])[:8]):
                band_c.append((s, n))
            else:
                band_d.append((s, n))
    band_a.sort(key=lambda x: -x[0])
    queue = ([n for _, n in band_a] + [n for _, n in band_b]
             + [n for _, n in band_c] + [n for _, n in band_d])
    return queue, {"A_top100k": len(band_a), "B_starred": len(band_b),
                   "C_hinted": len(band_c), "D_tail": len(band_d)}


# --------------------------------------------------------------------------
# KB sqlite (append-only, WAL)
# --------------------------------------------------------------------------
def db_init():
    # check_same_thread=False: the writer thread owns this connection
    db = sqlite3.connect(KB_DB, timeout=60, check_same_thread=False)
    db.executescript("""
    PRAGMA journal_mode=WAL;
    PRAGMA synchronous=NORMAL;
    CREATE TABLE IF NOT EXISTS evidence (
        repo TEXT, band TEXT, signal TEXT, detail TEXT, weight INTEGER
    );
    CREATE INDEX IF NOT EXISTS idx_evi_sig ON evidence(signal);
    CREATE INDEX IF NOT EXISTS idx_evi_repo ON evidence(repo);
    CREATE TABLE IF NOT EXISTS repos (
        repo TEXT PRIMARY KEY, status TEXT, files INTEGER,
        sigs INTEGER, ts REAL, dup_of TEXT
    );
    """)
    db.commit()
    return db


class DbWriter(threading.Thread):
    """single writer thread: batches evidence rows into sqlite."""

    def __init__(self, db):
        super().__init__(daemon=True)
        self.db = db
        self.q = queue.Queue(maxsize=50_000)

    def run(self):
        while True:
            batch = []
            # block for first item, then drain up to 4000 more
            item = self.q.get()
            if item is None:
                break
            batch.append(item)
            try:
                while len(batch) < 4000:
                    batch.append(self.q.get_nowait())
            except queue.Empty:
                pass
            try:
                with self.db:
                    self.db.executemany(
                        "INSERT INTO evidence VALUES (?,?,?,?,?)", batch)
                    self.db.commit()
            except sqlite3.Error as e:
                print(f"[db] batch error: {e}", flush=True)

    def log_repo(self, repo, status, files, sigs, dup_of=""):
        self.q.put(None)  # flush barrier is overkill; status row via separate conn
        # simpler: direct write from caller thread is fine for status rows


# --------------------------------------------------------------------------
# scanning
# --------------------------------------------------------------------------
def scan_bytes(content: str, found: dict, detail_out: list, repo: str,
               fname: str = ""):
    """Scan one file's text (GOD MOD v2.2 per-line deep mode).

    Counts EVERY occurrence on EVERY line (finditer, not first-match
    search); records one aggregated evidence row per signal with
    file:line context and the true hit count as weight. No 400-row cap.
    """
    file_hits = {}   # signal -> [n_hits, first_line_no, first_snippet]

    def _ctx(line_no, snippet):
        loc = f"{fname}:{line_no}" if fname else f"L{line_no}"
        return f"{loc}: {snippet[:60]}"

    # function-name pass: every def/function/class name in the file
    for m in FUNC_DEF.finditer(content):
        name = m.group(1) or m.group(2)
        if not name:
            continue
        if FUNC_KEYWORDS.search(name):
            key = ("func", name[:60])
            file_hits[key] = file_hits.get(key, 0) + 1

    # signal pass: every match on every line
    for cat, name, rx in COMPILED:
        if name in found and name not in file_hits:
            # already found in an earlier file of this repo; still count here
            pass
        n = 0
        first_line = 0
        first_snip = ""
        for m in rx.finditer(content):
            if n == 0:
                first_line = content.count("\n", 0, m.start()) + 1
                first_snip = m.group(0)
            n += 1
        if n:
            found[name] = cat
            file_hits[("scan", name)] = [n, first_line, first_snip]

    for (kind, key), val in file_hits.items():
        if kind == "func":
            detail_out.append((repo, "func", key, fname[:40], val))
        else:
            n, ln, snip = val
            detail_out.append((repo, "scan", key, _ctx(ln, snip), n))
    return file_hits


def process_repo(repo: str, band: str, db_status):
    """Stream one repo tarball through the scanner. Never touches disk."""
    url = f"https://codeload.github.com/{repo}/tar.gz/HEAD"
    req = urllib.request.Request(url, headers={
        "Authorization": f"Bearer {TOKEN}",
        "User-Agent": "THANOS-FIX-GODMOD-harvester",
    })
    t0 = time.time()
    found = {}
    details = []
    n_files = 0
    try:
        # single buffered read (capped): one request per repo, no double fetch
        with urllib.request.urlopen(req, timeout=40) as resp:
            data = resp.read(TARBALL_MAX + 1)
        if len(data) > TARBALL_MAX:
            return ("toobig", 0, 0, None, None)
        try:
            tf = tarfile.open(fileobj=io.BytesIO(data), mode="r:gz")
        except tarfile.TarError:
            return ("badtar", 0, 0, None, None)
        members = [m for m in tf.getmembers()
                   if m.isfile()
                   and os.path.splitext(m.name)[1].lower() in SCAN_EXT
                   and 0 < m.size <= TEXT_MAX]
        for m in members[:MAX_FILES]:
            try:
                fobj = tf.extractfile(m)
                raw = fobj.read()
            except Exception:
                continue
            n_files += 1
            try:
                text = raw.decode("utf-8")
            except UnicodeDecodeError:
                text = raw.decode("latin-1", errors="replace")
            scan_bytes(text, found, details, repo, fname=m.name)
        # content fingerprint for fork dedup: hash of sorted member names+sizes
        fp_src = hashlib_str("|".join(sorted(
            f"{m.name}:{m.size}" for m in members[:200])))
        status = "ok"
        elapsed = time.time() - t0
        return (status, n_files, len(found), details, (fp_src, elapsed))
    except urllib.error.HTTPError as e:
        return (f"http{e.code}", 0, 0, None, None)
    except Exception as e:
        return (f"error:{type(e).__name__}", 0, 0, None, None)


def hashlib_str(s: str) -> str:
    import hashlib
    return hashlib.sha1(s.encode()).hexdigest()


# --------------------------------------------------------------------------
# continuous worker pool
# --------------------------------------------------------------------------
def load_done():
    done = set()
    if os.path.exists(STATE):
        try:
            with open(STATE) as f:
                done = set(json.load(f).get("done", []))
                if isinstance(done, list):
                    done = set(done)
        except (json.JSONDecodeError, OSError):
            pass
    return done


def append_event(evt: dict):
    with open(f"{HARVEST}/events.jsonl", "a") as f:
        f.write(json.dumps(evt) + "\n")


def main():
    # single-instance lock
    lock_fd = open(LOCK, "w")
    try:
        fcntl.flock(lock_fd, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError:
        print("another harvester instance is running; exiting", flush=True)
        return

    db = db_init()
    print("building queue from 1M corpus...", flush=True)
    t0 = time.time()
    queue_list, bands = build_queue()
    done = load_done()
    dup_fp = {}                       # fingerprint -> first repo
    if os.path.exists(f"{HARVEST}/fingerprints.json"):
        dup_fp = json.load(open(f"{HARVEST}/fingerprints.json"))
    print(f"queue: {len(queue_list)} repos {bands} "
          f"(already done: {len(done)}) built in {time.time()-t0:.0f}s", flush=True)

    pending = [r for r in queue_list if r not in done]
    print(f"pending: {len(pending)}", flush=True)

    # shared status writer (evidence goes through the batch writer)
    writer = DbWriter(db)
    writer.start()

    stat = {"ok": 0, "dup": 0, "toobig": 0, "http404": 0,
            "http403": 0, "other_fail": 0, "signals": 0}
    t_start = time.time()
    processed = 0
    done_list = []

    def worker(rb):
        repo, band = rb
        status, files, sigs, details, extra = process_repo(repo, band, db)
        return repo, band, status, files, sigs, details, extra

    # band map derived once from the queue build (fam/starred = A etc.)
    with cf.ThreadPoolExecutor(max_workers=12) as ex:
        futures = set()
        it = iter(pending)
        for _ in range(48):
            try:
                futures.add(ex.submit(worker, (next(it), "A")))
            except StopIteration:
                break

        while futures:
            done_f, _ = cf.wait(futures, return_when=cf.FIRST_COMPLETED)
            for fut in done_f:
                futures.discard(fut)
                repo, band, status, files, sigs, details, extra = fut.result()
                processed += 1
                done_list.append(repo)
                if status == "ok":
                    if extra:
                        fp, _elapsed = extra
                        if fp in dup_fp and dup_fp[fp] != repo:
                            status = "dup"
                            stat["dup"] += 1
                            append_event({"r": repo, "s": "dup",
                                          "of": dup_fp[fp], "t": time.time()})
                        else:
                            dup_fp[fp] = repo
                    if status == "ok":
                        stat["ok"] += 1
                        stat["signals"] += sigs
                        for row in details:
                            writer.q.put((row[0], band, row[2], row[3], 1))
                        append_event({"r": repo, "s": "ok", "f": files,
                                      "g": sigs, "t": time.time()})
                elif status.startswith("http"):
                    key = ("http404" if "404" in status else
                           "http403" if "403" in status else "other_fail")
                    stat[key] += 1
                elif status == "toobig":
                    stat["toobig"] += 1
                else:
                    stat["other_fail"] += 1
                try:
                    futures.add(ex.submit(worker, (next(it), "A")))
                except StopIteration:
                    pass
                if processed % 200 == 0:
                    save_state(done_list, stat, t_start, processed, bands,
                               dup_fp)
                    done_list = []
                    rate = processed / max(1.0, time.time() - t_start)
                    print(f"[{processed}] {rate:.1f}/s ok={stat['ok']} "
                          f"dup={stat['dup']} signals={stat['signals']} "
                          f"fails={stat['http404']+stat['http403']+stat['other_fail']} "
                          f"toobig={stat['toobig']}", flush=True)
    save_state(done_list, stat, t_start, processed, bands, dup_fp, final=True)
    writer.q.put(None)
    writer.join(timeout=30)
    print("harvest complete:", stat, flush=True)


def save_state(new_done, stat, t_start, processed, bands, dup_fp,
               final=False):
    # merge into persistent state file
    try:
        prev = {}
        if os.path.exists(STATE):
            with open(STATE) as f:
                prev = json.load(f)
        done = set(prev.get("done", []))
        done.update(new_done)
        out = {"done": sorted(done), "stat": stat,
               "processed_total": prev.get("processed_total", 0) + len(new_done),
               "bands": bands,
               "updated": time.time(), "started": t_start}
        tmp = STATE + ".tmp"
        with open(tmp, "w") as f:
            json.dump(out, f)
        os.replace(tmp, STATE)
        with open(f"{HARVEST}/fingerprints.json", "w") as f:
            json.dump(dup_fp, f)
    except Exception as e:
        print(f"[state] save error: {e}", flush=True)


if __name__ == "__main__":
    main()
