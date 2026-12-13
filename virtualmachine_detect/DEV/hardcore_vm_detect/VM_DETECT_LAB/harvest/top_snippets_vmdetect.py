# -*- coding: utf-8 -*-
"""HARDCORE_EAT hasadı — en yüksek puanlı gerçek VM tespit/engelleme/bypass kodları.
Kaynak repo atıfı yorum satırında (gh_hardcore.py üretimi)"""

# --------------------------------------------------------------------
# KAYNAK: github.com/km851/amd-svm-hv (puan 792.5)
def scan_for_pattern(pattern_bytes, section_name=".text"):
    """Scan for byte pattern in a section."""
    memory = currentProgram.getMemory()
    block = memory.getBlock(section_name)
    if block is None:
        # Try PAGE section
        block = memory.getBlock("PAGE")
    if block is None:
        return []
    
    results = []
    addr = block.getStart()
    end = block.getEnd()
    
    while addr is not None and addr.compareTo(end) < 0:
        addr = memory.findBytes(addr, pattern_bytes, None, True, monitor)
        if addr is not None and addr.compareTo(end) < 0:
            results.append(addr)
            addr = addr.add(1)
    return results

print("=" * 60)
print("FindKernelOffsets — Scanning ntoskrnl.exe")
print("=" * 60)

image_base = currentProgram.getImageBase()
print("Image base: %s" % str(image_base))

# ============================================================

# --------------------------------------------------------------------
# KAYNAK: github.com/hyperdbg/hyperdbg (puan 790.5)
async def DebuggerModuleTestingBRAM_test(dut):
    """Test hwdbg module (with pre-defined BRAM)"""

    #
    # Assert initial output is unknown
    #
    assert LogicArray(dut.io_outputPin_0.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_1.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_2.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_3.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_4.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_5.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_6.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_7.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_8.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_9.value) == LogicArray("X")
    assert LogicArray(dut.io_outputPin_10.value) == LogicArray("X")
    assert

# --------------------------------------------------------------------
# KAYNAK: github.com/hyperdbg/hyperdbg (puan 790.5)
async def DebuggerPacketReceiver_test(dut):
    """Test DebuggerPacketReceiver module"""

    #
    # Assert initial output is unknown
    #
    assert LogicArray(dut.io_rdWrAddr.value) == LogicArray("XXXXXXXXXXXXX")
    assert LogicArray(dut.io_requestedActionOfThePacketOutput.value) == LogicArray("XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX")
    assert LogicArray(dut.io_requestedActionOfThePacketOutputValid.value) == LogicArray("X")
    assert LogicArray(dut.io_dataValidOutput.value) == LogicArray("X")
    assert LogicArray(dut.io_receivingData.value) == LogicArray("XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX")
    assert LogicArray(dut.io_finishedReceivingBuffer.value) == LogicArray("X")

    clock = Clock(dut.clock, 10, units="ns")  # Create a 10ns period clock on port clock
    
    #
    # Start the clock. Start it low to avoid issues on the first RisingEdge
    #
    cocotb.start_soon(clock.start(star

# --------------------------------------------------------------------
# KAYNAK: github.com/hyperdbg/hyperdbg (puan 790.5)
async def DebuggerPacketSender_test(dut):
    """Test DebuggerPacketSender module"""

    #
    # Assert initial output is unknown
    #
    assert LogicArray(dut.io_psOutInterrupt.value) == LogicArray("X")
    assert LogicArray(dut.io_rdWrAddr.value) == LogicArray("XXXXXXXXXXXXX")
    assert LogicArray(dut.io_wrEna.value) == LogicArray("X")
    assert LogicArray(dut.io_wrData.value) == LogicArray("XXXXXXXXXXXXXXXXXXXXXXXXXXXXXXXX")
    assert LogicArray(dut.io_sendWaitForBuffer.value) == LogicArray("X")
    assert LogicArray(dut.io_finishedSendingBuffer.value) == LogicArray("X")

    clock = Clock(dut.clock, 10, units="ns")  # Create a 10ns period clock on port clock
    
    #
    # Start the clock. Start it low to avoid issues on the first RisingEdge
    #
    cocotb.start_soon(clock.start(start_high=False))
    
    dut._log.info("Initialize and reset module")

    #
    # Initial va

# --------------------------------------------------------------------
# KAYNAK: github.com/at0m-b0mb/vmware-hidden-mode (puan 686.0)
def is_vmware_mac(mac: str) -> bool:
    return mac.upper()[:8] in VMWARE_OUIS


# ═══════════════════════════════════════════════════════════════════════════════
#  PATCH MODE
# ═══════════════════════════════════════════════════════════════════════════════

def is_vm_running(vmx_path: Path) -> bool:
    """Check if the VM appears to be running by looking for .lck directories."""
    lck_dir = vmx_path.with_suffix(".vmx.lck")
    return lck_dir.is_dir()


def restore_vmx(vmx_path: Path, force: bool = False) -> None:
    if is_vm_running(vmx_path):
        if force:
            print("  [!] VM appears RUNNING — restoring anyway (--force)")
        else:
            print(f"\n  [!] VM appears to be RUNNING (lock directory exists).", file=sys.stderr)
            print(f"      Shut down the VM before restoring to avoid corruption.", file=sys.stderr)
            print(f"      Use --force to

# --------------------------------------------------------------------
# KAYNAK: github.com/at0m-b0mb/vmware-hidden-mode (puan 686.0)
def is_vm_running(vmx_path: Path) -> bool:
    """Check if the VM appears to be running by looking for .lck directories."""
    lck_dir = vmx_path.with_suffix(".vmx.lck")
    return lck_dir.is_dir()


def restore_vmx(vmx_path: Path, force: bool = False) -> None:
    if is_vm_running(vmx_path):
        if force:
            print("  [!] VM appears RUNNING — restoring anyway (--force)")
        else:
            print(f"\n  [!] VM appears to be RUNNING (lock directory exists).", file=sys.stderr)
            print(f"      Shut down the VM before restoring to avoid corruption.", file=sys.stderr)
            print(f"      Use --force to override this check.", file=sys.stderr)
            sys.exit(1)
    backup = vmx_path.with_suffix(".vmx.bak")
    if not backup.exists():
        print(f"\n  [!] No backup found: {backup}", file=sys.stderr)
        sys.exit(1)
    vmx_path.write_text(backup.re

# --------------------------------------------------------------------
# KAYNAK: github.com/at0m-b0mb/vmware-hidden-mode (puan 686.0)
def restore_vmx(vmx_path: Path, force: bool = False) -> None:
    if is_vm_running(vmx_path):
        if force:
            print("  [!] VM appears RUNNING — restoring anyway (--force)")
        else:
            print(f"\n  [!] VM appears to be RUNNING (lock directory exists).", file=sys.stderr)
            print(f"      Shut down the VM before restoring to avoid corruption.", file=sys.stderr)
            print(f"      Use --force to override this check.", file=sys.stderr)
            sys.exit(1)
    backup = vmx_path.with_suffix(".vmx.bak")
    if not backup.exists():
        print(f"\n  [!] No backup found: {backup}", file=sys.stderr)
        sys.exit(1)
    vmx_path.write_text(backup.read_text(encoding="utf-8"), encoding="utf-8")
    print(f"\n  Restored: {vmx_path} ← {backup}\n")


def patch_vmx(vmx_path: Path, aggressive: bool = False, force: bool = False,
              dry_run: bo

# --------------------------------------------------------------------
# KAYNAK: github.com/at0m-b0mb/vmware-hidden-mode (puan 686.0)
def patch_vmx(vmx_path: Path, aggressive: bool = False, force: bool = False,
              dry_run: bool = False) -> None:
    print(f"\n  vmstealth — patch mode\n  {'─'*50}")
    print(f"  Target : {vmx_path}")

    if is_vm_running(vmx_path):
        if force:
            print("  [!] VM appears RUNNING — continuing anyway (--force)")
        else:
            print(f"\n  [!] VM appears to be RUNNING (lock directory exists).", file=sys.stderr)
            print(f"      Shut down the VM before patching to avoid corruption.", file=sys.stderr)
            print(f"      Use --force to override this check.", file=sys.stderr)
            sys.exit(1)

    original = vmx_path.read_text(encoding="utf-8", errors="replace")
    lines = original.splitlines()

    backup = vmx_path.with_suffix(".vmx.bak")
    if not backup.exists():
        backup.write_text(original, encoding="utf-8")
        prin

# --------------------------------------------------------------------
# KAYNAK: github.com/at0m-b0mb/vmware-hidden-mode (puan 686.0)
def scan_vmx(vmx_path: Path, as_json: bool = False) -> int:
    if not as_json:
        print(f"\n  vmstealth — scan / audit mode\n  {'─'*50}")
        print(f"  Target : {vmx_path}\n")

    text = vmx_path.read_text(encoding="utf-8", errors="replace")
    kv: dict[str, str] = {}
    for line in text.splitlines():
        m = re.match(r'^([A-Za-z0-9_.\-]+)\s*=\s*"([^"]*)"', line)
        if m:
            kv[m.group(1).lower()] = m.group(2)

    results: list[tuple[str, str, str]] = []   # (status, label, note)

    def chk(label: str, key: str, expected: str, note: str = "") -> None:
        val = kv.get(key.lower())
        suffix = f"  ({note})" if note else ""
        if val is None:
            results.append(("FAIL", label, f'missing — should be "{expected}"{suffix}'))
        elif val.lower() != expected.lower():
            results.append(("FAIL", label, f'"{val}" → should be "{e

# --------------------------------------------------------------------
# KAYNAK: github.com/at0m-b0mb/vmware-hidden-mode (puan 686.0)
def write_guest_script(dest: Path) -> None:
    companion = Path(__file__).resolve().parent / COMPANION_PS1
    if not companion.exists():
        print(f"[!] Companion script not found: {companion}", file=sys.stderr)
        print(f"    {COMPANION_PS1} must live next to this script.", file=sys.stderr)
        sys.exit(1)
    if companion.resolve() == dest.resolve():
        print(f"  Guest script already in place: {dest}")
    else:
        dest.write_bytes(companion.read_bytes())
        print(f"  Guest script copied → {dest}")
    print(f"    Transfer to the Windows VM, then run:")
    print(f"    powershell -ExecutionPolicy Bypass -File .\\{COMPANION_PS1}\n")


# ═══════════════════════════════════════════════════════════════════════════════
#  ENTRY POINT
# ═══════════════════════════════════════════════════════════════════════════════

def main() -> None:
    p = argparse.ArgumentP

# --------------------------------------------------------------------
# KAYNAK: github.com/xhscfq/unrealvtdbg (puan 631.0)
def process(self, doc_list: List[DocBase]) -> None:
        for doc in doc_list:
            assert doc.type in [ DOC_GROUP, DOC_DEFINITION, DOC_ENUM, DOC_STRUCT, DOC_BITFIELD ]
            getattr(self, f'process_{doc.type}')(doc)

    def process_group(self, doc: DocGroup) -> None:
        pass

    def process_definition(self, doc: DocDefinition) -> None:
        pass

    def process_enum(self, doc: DocEnum) -> None:
        pass

    def process_enum_field(self, doc: DocEnumField) -> None:
        pass

    def process_struct(self, doc: DocStruct) -> None:
        pass

    def process_struct_field(self, doc: DocStructField) -> None:
        pass

    def process_bitfield(self, doc: DocBitfield) -> None:
        pass

    def process_bitfield_field(self, doc: DocBitfieldField) -> None:
        pass

    @staticmethod
    def _fix_text(text: str) -> str:
        text = text.repla

# --------------------------------------------------------------------
# KAYNAK: github.com/xhscfq/unrealvtdbg (puan 631.0)
def process_group(self, doc: DocGroup) -> None:
        pass

    def process_definition(self, doc: DocDefinition) -> None:
        pass

    def process_enum(self, doc: DocEnum) -> None:
        pass

    def process_enum_field(self, doc: DocEnumField) -> None:
        pass

    def process_struct(self, doc: DocStruct) -> None:
        pass

    def process_struct_field(self, doc: DocStructField) -> None:
        pass

    def process_bitfield(self, doc: DocBitfield) -> None:
        pass

    def process_bitfield_field(self, doc: DocBitfieldField) -> None:
        pass

    @staticmethod
    def _fix_text(text: str) -> str:
        text = text.replace('“', '"')
        text = text.replace('”', '"')
        text = text.replace('—', '-')
        text = text.replace('–', '-')
        text = text.replace('®', '(R)')
        text = text.replace('’', '\'')
        text = text.replace('•'

# --------------------------------------------------------------------
# KAYNAK: github.com/xhscfq/unrealvtdbg (puan 631.0)
def process_definition(self, doc: DocDefinition) -> None:
        pass

    def process_enum(self, doc: DocEnum) -> None:
        pass

    def process_enum_field(self, doc: DocEnumField) -> None:
        pass

    def process_struct(self, doc: DocStruct) -> None:
        pass

    def process_struct_field(self, doc: DocStructField) -> None:
        pass

    def process_bitfield(self, doc: DocBitfield) -> None:
        pass

    def process_bitfield_field(self, doc: DocBitfieldField) -> None:
        pass

    @staticmethod
    def _fix_text(text: str) -> str:
        text = text.replace('“', '"')
        text = text.replace('”', '"')
        text = text.replace('—', '-')
        text = text.replace('–', '-')
        text = text.replace('®', '(R)')
        text = text.replace('’', '\'')
        text = text.replace('•', '*')
        text = text.replace('≥', '>=')
        text = text.

# --------------------------------------------------------------------
# KAYNAK: github.com/xhscfq/unrealvtdbg (puan 631.0)
def process_enum(self, doc: DocEnum) -> None:
        pass

    def process_enum_field(self, doc: DocEnumField) -> None:
        pass

    def process_struct(self, doc: DocStruct) -> None:
        pass

    def process_struct_field(self, doc: DocStructField) -> None:
        pass

    def process_bitfield(self, doc: DocBitfield) -> None:
        pass

    def process_bitfield_field(self, doc: DocBitfieldField) -> None:
        pass

    @staticmethod
    def _fix_text(text: str) -> str:
        text = text.replace('“', '"')
        text = text.replace('”', '"')
        text = text.replace('—', '-')
        text = text.replace('–', '-')
        text = text.replace('®', '(R)')
        text = text.replace('’', '\'')
        text = text.replace('•', '*')
        text = text.replace('≥', '>=')
        text = text.replace('≤', '<=')
        text = text.replace('™', '(TM)')
        text = t

# --------------------------------------------------------------------
# KAYNAK: github.com/xhscfq/unrealvtdbg (puan 631.0)
def process_enum_field(self, doc: DocEnumField) -> None:
        pass

    def process_struct(self, doc: DocStruct) -> None:
        pass

    def process_struct_field(self, doc: DocStructField) -> None:
        pass

    def process_bitfield(self, doc: DocBitfield) -> None:
        pass

    def process_bitfield_field(self, doc: DocBitfieldField) -> None:
        pass

    @staticmethod
    def _fix_text(text: str) -> str:
        text = text.replace('“', '"')
        text = text.replace('”', '"')
        text = text.replace('—', '-')
        text = text.replace('–', '-')
        text = text.replace('®', '(R)')
        text = text.replace('’', '\'')
        text = text.replace('•', '*')
        text = text.replace('≥', '>=')
        text = text.replace('≤', '<=')
        text = text.replace('™', '(TM)')
        text = text.replace('←', '<-')
        text = text.replace('∗', '*')

# --------------------------------------------------------------------
# KAYNAK: github.com/xhscfq/unrealvtdbg (puan 631.0)
def process_struct(self, doc: DocStruct) -> None:
        pass

    def process_struct_field(self, doc: DocStructField) -> None:
        pass

    def process_bitfield(self, doc: DocBitfield) -> None:
        pass

    def process_bitfield_field(self, doc: DocBitfieldField) -> None:
        pass

    @staticmethod
    def _fix_text(text: str) -> str:
        text = text.replace('“', '"')
        text = text.replace('”', '"')
        text = text.replace('—', '-')
        text = text.replace('–', '-')
        text = text.replace('®', '(R)')
        text = text.replace('’', '\'')
        text = text.replace('•', '*')
        text = text.replace('≥', '>=')
        text = text.replace('≤', '<=')
        text = text.replace('™', '(TM)')
        text = text.replace('←', '<-')
        text = text.replace('∗', '*')

        return text

# --------------------------------------------------------------------
# KAYNAK: github.com/weltling/virtio-villain (puan 607.5)
def checks(esp):
    return [("x86-64 PE/COFF boot component", esp / name, validate_pe)
            for name in ESP_COMPONENTS.values()]


def chainload(prefix):
    return (
        "  search --no-floppy --set=root --file /HvLoader.efi\n"
        "  if chainloader /HvLoader.efi lxhvloader.dll "
        r"MSHV_ROOT=\\Windows MSHV_ENABLE=TRUE MSHV_SCHEDULER_TYPE=ROOT "
        "MSHV_X2APIC_POLICY=ENABLE "
        "MSHV_LOAD_OPTION=INCLUDETRACEMETADATA=1 MSHV_FORCE_NESTED=TRUE; then\n"
        "    if boot; then\n"
        f"      echo {prefix}-hyperv-loader-success\n"
        "    else\n"
        f"      echo {prefix}-error hyper-v-loader\n"
        "      halt\n"
        "    fi\n"
        "  else\n"
        f"    echo {prefix}-error chainloader\n"
        "    halt\n"
        "  fi\n"
        f"  echo {prefix}-hyperv-returned\n"
    )

# --------------------------------------------------------------------
# KAYNAK: github.com/weltling/virtio-villain (puan 607.5)
def resolve_firmware(firmware=None, *, offline=False):
    return boot.cloud_hypervisor_firmware(
        firmware, cache=create_build(ROOT).context().target / "firmware",
        offline=offline, installed=FIRMWARE)


def build_image(output, kernel, initramfs, cmdline, esp, firmware=FIRMWARE):
    return boot.build_image(
        output, kernel, initramfs, cmdline, firmware, files=hyperv_boot.files(esp), label=LABEL,
        title=TITLE, before_linux=BEFORE_LINUX + HYPERV_CHAINLOAD,
        after_linux=AFTER_LINUX, checks=hyperv_boot.checks(esp))


def prepare_image(cache, kernel, initramfs, esp, firmware):
    return boot.prepare_image(
        cache, kernel, initramfs, firmware, SHARED_CMDLINE,
        files=hyperv_boot.files(esp), label=LABEL,
        title=TITLE, before_linux=BEFORE_LINUX + HYPERV_CHAINLOAD,
        after_linux=AFTER_LINUX, checks=hyperv_boot.checks(esp))


def main

# --------------------------------------------------------------------
# KAYNAK: github.com/weltling/virtio-villain (puan 607.5)
def smbios_selection_option(tag):
    """Kernel command line option that makes lib/rig/init.c read SMBIOS."""
    return f"{tag}.config=smbios"


@dataclass
class Appliance:
    """Launch policy for a guest appliance.

    Rig owns selection, supervision, protocol checks and reporting. The
    consumer constructs the policy and supplies launch arguments. tag
    prefixes guest diagnostics and kernel command line options and
    protocol_prefix prefixes the verdict records, as in struct rig_appliance.
    """

    name: str
    contract: str
    binary: Path
    initramfs: Path
    tag: str = ""
    protocol_prefix: str = ""
    requires_control: bool = False
    host_shutdown: bool = False
    kernel: Optional[Path] = None
    kernel_build_hint: Optional[str] = None
    build_spec: Optional[BuildSpec] = None

    def __post_init__(self):
        if (not self.name or not isinstance(self.c

# --------------------------------------------------------------------
# KAYNAK: github.com/weltling/virtio-villain (puan 607.5)
def smbios_identity(run_id, tests, tag):
    """Encode a run ID and test selection for guests that read SMBIOS.

    The serial number holds the first 32 run ID characters and the version
    holds TAG: and the rest. The SKU holds the selected IDs joined with +.
    """
    if not re.fullmatch(r"[A-Za-z0-9_-]+", run_id):
        raise ValueError("Invalid run identifier")
    if len(run_id) > 2 * SMBIOS_FIELD_LIMIT - 1 - len(tag):
        raise ValueError("Run identifier exceeds the SMBIOS transport limit")
    selection = "+".join(tests)
    if (not tests or any(not re.fullmatch(r"[A-Za-z0-9_]+", test) for test in tests)
            or len(selection) > SMBIOS_SELECTION_LIMIT):
        raise ValueError("Invalid SMBIOS test selection")
    return SmbiosIdentity(run_id[:SMBIOS_FIELD_LIMIT],
                          f"{tag}:" + run_id[SMBIOS_FIELD_LIMIT:], selection)


def executable(value)

# --------------------------------------------------------------------
# KAYNAK: github.com/weltling/virtio-villain (puan 607.5)
def cloud_hypervisor_firmware(firmware=None, *, cache, offline=False,
                              installed=CLOUD_HYPERVISOR_FIRMWARE):
    """Select Cloud Hypervisor UEFI firmware.

    An explicit path is used as given. Otherwise the installed firmware is
    preferred. Without it, the latest cloud-hypervisor/edk2 release asset is
    verified against its published SHA256 and cached. An unreadable installed
    file is an error, not a download trigger.
    """
    if firmware is not None:
        return Path(firmware).resolve()
    try:
        installed.lstat()
    except FileNotFoundError:
        return artifacts.github_release_asset(
            CLOUD_HYPERVISOR_REPOSITORY, CLOUD_HYPERVISOR_ASSET, cache,
            offline=offline).resolve()
    return installed


def openvmm_firmware(output):
    """Return MSVM.fd from the pinned public mu_msvm release, verified and cached."""

# --------------------------------------------------------------------
# KAYNAK: github.com/weltling/virtio-villain (puan 607.5)
def openvmm_firmware(output):
    """Return MSVM.fd from the pinned public mu_msvm release, verified and cached."""
    output = Path(output).resolve()
    output.mkdir(parents=True, exist_ok=True)
    firmware = output / "MSVM.fd"
    with (output / ".lock").open("a+b") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        if firmware.exists():
            artifacts.verify(firmware, OPENVMM_FIRMWARE_SHA256)
            return firmware
        package = output / OPENVMM_ARCHIVE_NAME
        if package.exists():
            artifacts.verify(package, OPENVMM_ARCHIVE_SHA256)
        else:
            print(f"Downloading {OPENVMM_ARCHIVE_NAME}", flush=True)
            artifacts.download(OPENVMM_ARCHIVE_URL, package, expected=OPENVMM_ARCHIVE_SHA256)
        with tempfile.TemporaryDirectory(prefix=".extract-", dir=output) as temporary:
            staged = Path(temporary) / "MSVM.fd"

# --------------------------------------------------------------------
# KAYNAK: github.com/wesmar/wsa-next (puan 582.5)
def scan_target(label: str, kind: str, path: Path, p13: Platform, pnew: Platform, lib_classes,
                res13: dict[int, str], resnew: dict[str, int]):
    own = load_classes([path], with_code=True)
    if kind == 'server':
        # copies of platform classes inside the jar are shadowed by the platform at runtime
        shadow = p13.view('server')
        own = {k: v for k, v in own.items() if k not in shadow}
    own_all = {**lib_classes, **own} if label != 'pdk.notifications' else own
    r13 = Resolver(own_all, p13.view(kind))
    rnew = Resolver(own_all, pnew.view(kind))
    issues: dict[tuple, dict] = {}

    def add(kind_, key, where, extra=None):
        it = issues.setdefault((kind_,) + key, {'kind': kind_, 'ref': key, 'sites': set(), 'extra': extra})
        it['sites'].add(where)

    for cd in own.values():
        for m in cd.methods.values():
            where = f'{

# --------------------------------------------------------------------
# KAYNAK: github.com/wesmar/wsa-next (puan 582.5)
def scan_hooks(p13_tree: Tree, p13: Platform):
    """Calls from Android 13 framework code into com.microsoft.* (Microsoft's framework patches)."""
    hooks = defaultdict(set)
    for jar in p13.boot_jars + p13.server_jars:
        if jar.name == 'windows-system_server.jar':
            continue
        for origin, blob in dex_blobs(jar):
            for cd in Dex(blob, origin, with_code=True).classes():
                if cd.name.startswith(MS_PREFIXES):
                    hooks[f'{jar.name}: Microsoft class embedded in framework'].add(short(cd.name))
                    continue
                for m in cd.methods.values():
                    for rkind, ref in m.refs:
                        if rkind != 'const' and ref[0].lstrip('[').startswith(MS_PREFIXES):
                            callee = short(ref[0].lstrip('[')) + (('.' + ref[1]) if len(ref) > 1 else '')

# --------------------------------------------------------------------
# KAYNAK: github.com/wesmar/wsa-next (puan 582.5)
def patch(path):
    original = path.read_bytes()
    digest = hashlib.sha256(original).hexdigest()
    if digest == PATCHED:
        print("libstagefrighthw: already patched")
        return
    if digest != ORIGINAL:
        raise ValueError(f"{path}: unknown WSA 2407 input ({digest})")
    result = assemble(original)
    if (digest := hashlib.sha256(result).hexdigest()) != PATCHED:
        raise ValueError(f"unexpected patched SHA-256: {digest}")
    path.write_bytes(result)
    print(f"libstagefrighthw: verified x86 HEVC patch ({digest})")


def main():
    if len(sys.argv) != 2:
        print(f"Usage: {Path(sys.argv[0]).name} <libstagefrighthw.so>", file=sys.stderr)
        return 2
    try:
        patch(Path(sys.argv[1]))
    except (OSError, ValueError, struct.error) as error:
        print(f"libstagefrighthw: {error}", file=sys.stderr)
        return 1
    return 0


if __name__

# --------------------------------------------------------------------
# KAYNAK: github.com/wesmar/wsa-next (puan 582.5)
def patch_linker(data):
    if data[SITE:SITE + len(SITE_BYTES)] != SITE_BYTES:
        sys.exit("unexpected code at the OpenatForGuest site")
    if data[CAVE:CAVE + len(CAVE_CODE)] != bytes(len(CAVE_CODE)) or CAVE + len(CAVE_CODE) > SEGMENT_LIMIT:
        sys.exit("no free padding for the cave after the executable segment")
    data[CAVE:CAVE + len(CAVE_CODE)] = CAVE_CODE
    data[SITE:SITE + len(SITE_BYTES)] = b"\xe9" + rel32(SITE, CAVE) + b"\x90\x90"
    resize_load(data, 5, SEGMENT_VADDR, SEGMENT_VADDR + SEGMENT_SIZE, CAVE + len(CAVE_CODE))


def resize_load(data, flags, vaddr, old_end, new_end):
    """Grows the LOAD segment with these flags at vaddr from old_end to new_end."""
    phoff = struct.unpack_from("<Q", data, 0x20)[0]
    phentsize, phnum = struct.unpack_from("<HH", data, 0x36)
    for i in range(phnum):
        off = phoff + i * phentsize
        p_type, p_flags = struc

# --------------------------------------------------------------------
# KAYNAK: github.com/wesmar/wsa-next (puan 582.5)
def patch_va_list_and_gencode(data):
    expect(data, CONVERT_LEN_GT0, bytes.fromhex("4181e6ffffff7f"), "ConvertVAList len > 0")
    expect(data, CONVERT_RESUME, bytes.fromhex("488b4320"), "ConvertVAList resume")
    expect(data, CTOR, bytes.fromhex("554889e58b4e18"), "GuestVAListParams constructor")
    expect(data, 0x351824, bytes.fromhex("e887b51000"), "end of the constructor's assert")

    # The constructor: mark "not read yet" (gr_offs = -1) and keep the guest's va_list pointer.
    stub = bytes.fromhex("c707ffffffff" "48897710" "c3")  # movl $-1,(%rdi); movq %rsi,0x10(%rdi); ret
    data[CTOR:VA_CAVE] = stub + b"\xcc" * (VA_CAVE - CTOR - len(stub))
    data[CONVERT_LEN_GT0:CONVERT_RESUME] = b"\xe9" + rel32(CONVERT_LEN_GT0, VA_CAVE) + b"\x90\x90"

    cave = bytearray()
    fix = {}

    def emit(hex_str, label=None):
        if label:
            fix[label] = len(cave)
        cav

# --------------------------------------------------------------------
# KAYNAK: github.com/wesmar/wsa-next (puan 582.5)
def patch_null_env(data):
    for f in JVM_TRAMPOLINES:
        expect(data, f, JVM_PROLOGUE, f"JavaVM trampoline 0x{f:x}")
        expect(data, f + JVM_LOAD_P_ENV, bytes.fromhex("4c8b6608"), f"JNIEnv** load at 0x{f:x}")
        expect(data, f + JVM_LOCK_CALL, b"\xe8" + rel32(f + JVM_LOCK_CALL, MUTEX_LOCK_PLT), f"lock call at 0x{f:x}")
    expect(data, JVM_EPILOGUE, bytes.fromhex("64488b042528000000483b45d8750d4883c4105b415c415e415f5dc3"),
           "AttachCurrentThread's epilogue")
    expect(data, JVM_CHECK, b"\xcc" * (JVM_CHECK_END - JVM_CHECK), "padding after the CheckMachineIR caves")
    expect(data, JVM_ERR, b"\xcc" * (JVM_ERR_END - JVM_ERR), "padding after AttachCurrentThread")

    check = bytes.fromhex("4d85e4")                                        # testq %r12, %r12
    check += b"\x0f\x85" + rel32_next(JVM_CHECK + len(check) + 6, MUTEX_LOCK_PLT)  # jne std::mutex::lock

# --------------------------------------------------------------------
# KAYNAK: github.com/hoshimin/kernel-bridge (puan 567.5)
def cpuid(self, function_id_eax):
            info = self.CpuidInfo()
            status = self.__kb.KbCpuid(c_uint(function_id_eax), byref(info))
            return status, info

        def cpuidex(self, function_id_eax, subfunction_id_ecx):
            info = self.CpuidInfo()
            status = self.__kb.KbCpuidEx(c_uint(function_id_eax), c_uint(subfunction_id_ecx), byref(info))
            return status, info

        def rdpmc(self, index):
            value = c_uint64()
            status = self.__kb.KbReadPmc(c_uint(index), byref(value))
            return status, value

        def rdtsc(self):
            value = c_uint64()
            status = self.__kb.KbReadTsc(byref(value))
            return status, value

        def rdtscp(self):
            value = c_uint64()
            aux = c_uint()
            status = self.__kb.KbReadTsc(byref(value), byref(aux))

# --------------------------------------------------------------------
# KAYNAK: github.com/hoshimin/kernel-bridge (puan 567.5)
def cpuidex(self, function_id_eax, subfunction_id_ecx):
            info = self.CpuidInfo()
            status = self.__kb.KbCpuidEx(c_uint(function_id_eax), c_uint(subfunction_id_ecx), byref(info))
            return status, info

        def rdpmc(self, index):
            value = c_uint64()
            status = self.__kb.KbReadPmc(c_uint(index), byref(value))
            return status, value

        def rdtsc(self):
            value = c_uint64()
            status = self.__kb.KbReadTsc(byref(value))
            return status, value

        def rdtscp(self):
            value = c_uint64()
            aux = c_uint()
            status = self.__kb.KbReadTsc(byref(value), byref(aux))
            return status, value, aux

    class VirtualMemory:
        def __init__(self, kb):
            self.__kb = kb

        def alloc_kernel_memory(self, size, executable):
            ptr

# --------------------------------------------------------------------
# KAYNAK: github.com/hoshimin/kernel-bridge (puan 567.5)
def rdtsc(self):
            value = c_uint64()
            status = self.__kb.KbReadTsc(byref(value))
            return status, value

        def rdtscp(self):
            value = c_uint64()
            aux = c_uint()
            status = self.__kb.KbReadTsc(byref(value), byref(aux))
            return status, value, aux

    class VirtualMemory:
        def __init__(self, kb):
            self.__kb = kb

        def alloc_kernel_memory(self, size, executable):
            ptr = c_uint64()
            status = self.__kb.KbAllocKernelMemory(c_uint(size), c_byte(executable), byref(ptr))
            return status, ptr

        def free_kernel_memory(self, ptr):
            return self.__kb.KbFreeKernelMemory(c_uint64(ptr))

        def alloc_non_cached_memory(self, size):
            ptr = c_uint64()
            status = self.__kb.KbAllocNonCachedMemory(c_uint(size), byref(ptr))

# --------------------------------------------------------------------
# KAYNAK: github.com/hoshimin/kernel-bridge (puan 567.5)
def rdtscp(self):
            value = c_uint64()
            aux = c_uint()
            status = self.__kb.KbReadTsc(byref(value), byref(aux))
            return status, value, aux

    class VirtualMemory:
        def __init__(self, kb):
            self.__kb = kb

        def alloc_kernel_memory(self, size, executable):
            ptr = c_uint64()
            status = self.__kb.KbAllocKernelMemory(c_uint(size), c_byte(executable), byref(ptr))
            return status, ptr

        def free_kernel_memory(self, ptr):
            return self.__kb.KbFreeKernelMemory(c_uint64(ptr))

        def alloc_non_cached_memory(self, size):
            ptr = c_uint64()
            status = self.__kb.KbAllocNonCachedMemory(c_uint(size), byref(ptr))
            return status, ptr

        def free_non_cached_memory(self, ptr, size):
            return self.__kb.KbFreeNonCachedMemory(c_uint64(

# --------------------------------------------------------------------
# KAYNAK: github.com/hoshimin/kernel-bridge (puan 567.5)
def probe_and_lock_pages(self, pid, mdl, processor_mode, lock_operation):
            return self.__kb.KbProbeAndLockPages(
                c_uint(pid),
                c_uint64(mdl),
                c_uint(processor_mode),
                c_uint(lock_operation)
            )

        def map_mdl(self, src_pid, dst_pid, mdl, need_probe_and_lock, map_to_address_space,
                    protect, cache_type, user_requested_address):
            ptr = c_uint64()
            status = self.__kb.KbMapMdl(
                byref(ptr),
                c_uint64(src_pid),
                c_uint64(dst_pid),
                c_uint64(mdl),
                c_byte(need_probe_and_lock),
                c_uint(map_to_address_space),
                c_uint(protect),
                c_uint(cache_type),
                c_uint64(user_requested_address)
            )
            return status, ptr

# --------------------------------------------------------------------
# KAYNAK: github.com/hoshimin/kernel-bridge (puan 567.5)
def get_virtual_for_physical(self, physical_address):
            ptr = c_uint64()
            status = self.__kb.KbGetVirtualForPhysical(c_uint64(physical_address), byref(ptr))
            return status, ptr

        def read_physical_memory(self, physical_address, buffer, size, caching_type):
            return self.__kb.KbReadPhysicalMemory(
                c_uint64(physical_address),
                c_void_p(buffer),
                c_uint(size),
                c_uint(caching_type)
            )

        def write_physical_memory(self, physical_address, buffer, size, caching_type):
            return self.__kb.KbWritePhysicalMemory(
                c_uint64(physical_address),
                c_void_p(buffer),
                c_uint(size),
                c_uint(caching_type)
            )

        def read_dmi_memory(self, buffer, size):
            return self.__kb.KbReadDm

# --------------------------------------------------------------------
# KAYNAK: github.com/xen-project/xen (puan 562.0)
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
# KAYNAK: github.com/xen-project/xen (puan 562.0)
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
# KAYNAK: github.com/xen-project/xen (puan 562.0)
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
# KAYNAK: github.com/xen-project/xen (puan 562.0)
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
# KAYNAK: github.com/xen-project/xen (puan 562.0)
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
# KAYNAK: github.com/xen-project/xen (puan 562.0)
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
# KAYNAK: github.com/huai-tian/gepthooks (puan 543.0)
def disasm_window(pe, center_rva, before=0x100, after=0x60,
                  mark="<<<<<<"):
    off, sec = pe.rva2off(center_rva)
    if off is None:
        print("RVA 0x%X not mapped in any section" % center_rva)
        return
    sw = sweep_start(pe, max(off - before, 0))
    sw_rva = pe.off2rva(sw)[0]
    md = Cs(CS_ARCH_X86, CS_MODE_64)
    seen = False
    for ins in md.disasm(pe.data[sw:sw + (center_rva - sw_rva) + after],
                         sw_rva):
        tag = ""
        if ins.address == center_rva:
            tag = "   %s" % mark
            seen = True
        ann = ""
        if ins.mnemonic in ("call", "jmp") and ins.op_str.startswith("0x"):
            tgt = int(ins.op_str, 16)
            for (v, n) in pe.nearest_exports(tgt, 1):
                if v == tgt:
                    ann = "   ; %s" % n
        print("  0x%X: %-26s %s %s%s"
              % (ins.addr

# --------------------------------------------------------------------
# KAYNAK: github.com/huai-tian/gepthooks (puan 543.0)
def _scan_branches(pe, target_rva, opcodes=(0xE8, 0xE9)):
    """yield (src_rva, op) for every E8/E9 rel32 in exec sections whose
    target == target_rva. Fast: bytes.find jumps + arithmetic RVA (no
    per-byte off2rva calls)."""
    for (name, va, vsz, ro, rsz) in pe.secs:
        if name not in (".text", "PAGE", "PAGEDATA", "PAGELK", "PAGEVRFY"):
            continue
        blob = pe.data
        for op in opcodes:
            pos = ro
            needle = bytes([op])
            end = ro + rsz - 5
            while True:
                o = blob.find(needle, pos, end)
                if o < 0:
                    break
                pos = o + 1
                rel = struct.unpack_from("<i", blob, o + 1)[0]
                src_rva = o - ro + va
                if src_rva + 5 + rel == target_rva:
                    yield src_rva, op


def cmd_callers(pe, args):
    tgt = parse_rva

# --------------------------------------------------------------------
# KAYNAK: github.com/huai-tian/gepthooks (puan 543.0)
def cmd_bugcheck(pe, args):
    code = parse_rva(args.code)
    ke = pe.exports.get("KeBugCheckEx")
    if not ke:
        sys.exit("KeBugCheckEx export not found")
    print("KeBugCheckEx @0x%X; scanning for `mov ecx,<code>` (B9 xx xx xx xx)"
          " near direct branches to it..." % ke)
    # KeBugCheckEx is noreturn: compilers emit jmp (E9) from raise sites
    # and call (E8) from generic wrappers - scan both.
    sites = 0
    for (src_rva, op) in _scan_branches(pe, ke):
        off = pe.rva2off(src_rva)[0]
        # look back up to 0x20 bytes for `mov ecx, imm32` == code
        found = False
        for back in range(5, 0x25):
            p = off - back
            if p < 0 or pe.data[p] != 0xB9:
                continue
            imm = struct.unpack_from("<I", pe.data, p + 1)[0]
            if imm == code:
                site = src_rva - back
                print("\n=== Ke

# --------------------------------------------------------------------
# KAYNAK: github.com/siemens/jailhouse (puan 518.5)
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
# KAYNAK: github.com/siemens/jailhouse (puan 518.5)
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
# KAYNAK: github.com/siemens/jailhouse (puan 518.5)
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
# KAYNAK: github.com/siemens/jailhouse (puan 518.5)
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
# KAYNAK: github.com/siemens/jailhouse (puan 518.5)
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
# KAYNAK: github.com/virtio-win/kvm-guest-drivers-windows (puan 514.5)
def detect_interface(target_ip):
    """Auto-detect network interface name for a given target IP via routing table.

    Prints what the route lookup returned so an empty result can be
    told apart from a parsing failure (the reason packets_received
    stays 0 in ntttcp-for-linux without --show-nic-packets).
    """
    try:
        out = subprocess.check_output(["ip", "route", "get", target_ip],
                                      text=True, stderr=subprocess.DEVNULL,
                                      timeout=5)
        m = re.search(r'dev\s+(\S+)', out)
        iface = m.group(1) if m else ""
        if not iface:
            print(f"[!] route lookup for {target_ip} returned no 'dev <iface>': "
                  f"{out.strip()[:200]!r}")
        return iface
    except Exception as e:
        print(f"[!] 'ip route get {target_ip}' failed: {e}")
        return ""

# Thread coun

# --------------------------------------------------------------------
# KAYNAK: github.com/virtio-win/kvm-guest-drivers-windows (puan 514.5)
def probe_bound_ports(proto, pid):
    """Return the set of local data ports bound by the given pid.

    Uses netstat on Windows and ss on Linux. Returns None when the listing
    tool itself failed, so the caller can degrade to a fixed delay quickly
    instead of polling a broken probe for the whole timeout.
    """
    try:
        if IS_WINDOWS:
            r = subprocess.run(["netstat", "-ano", "-p",
                                "tcp" if proto == "TCP" else "udp"],
                               capture_output=True, text=True, timeout=5)
        else:
            r = subprocess.run(["ss", "-tlnp" if proto == "TCP" else "-ulnp"],
                               capture_output=True, text=True, timeout=5)
    except Exception:
        return None
    if r.returncode != 0:
        return None
    ports = set()
    for line in r.stdout.splitlines():
        parts = line.split()

# --------------------------------------------------------------------
# KAYNAK: github.com/virtio-win/kvm-guest-drivers-windows (puan 514.5)
def detect_interface(target_ip):
    """Auto-detect network interface name for a given target IP via routing table."""
    try:
        out = subprocess.check_output(["ip", "route", "get", target_ip],
                                      text=True, stderr=subprocess.DEVNULL,
                                      timeout=5)
        m = re.search(r'dev\s+(\S+)', out)
        return m.group(1) if m else ""
    except Exception:
        return ""

def validate_request(proto, size, threads, target_ip, duration):
    """Validate a test request received over the control socket.

    Returns an error string, or None when the request is valid.
    All fields are attacker-controlled input and are also used to build
    the ntttcp command line, so nothing may pass through unchecked.
    """
    if proto not in ("TCP", "UDP"):
        return f"bad proto '{proto}'"
    try:
        size_i, threads_i

# --------------------------------------------------------------------
# KAYNAK: github.com/atomsprout/vphone-windows (puan 509.0)
def check(ok):
    if not ok:
        raise C.WinError(C.get_last_error())
    return ok


def creation(h):
    times = (U64 * 4)()
    check(GetProcessTimes(h, *(C.byref(times, i * 8) for i in range(4))))
    return times[0]


def processes(details=False):
    """Enumerate names even when opening another user's process is denied."""
    class Entry(C.Structure):
        _fields_ = [("size", W.DWORD), ("usage", W.DWORD), ("pid", W.DWORD),
                    ("heap", SIZE), ("module", W.DWORD), ("threads", W.DWORD),
                    ("parent", W.DWORD), ("priority", C.c_long), ("flags", W.DWORD),
                    ("exe", W.WCHAR * 260)]
    snapshot = bind(k, "CreateToolhelp32Snapshot", W.HANDLE, W.DWORD, W.DWORD)
    first = bind(k, "Process32FirstW", W.BOOL, W.HANDLE, PTR)
    next_ = bind(k, "Process32NextW", W.BOOL, W.HANDLE, PTR)
    h = snapshot(2, 0)
    if h == PTR(-1).valu

# --------------------------------------------------------------------
# KAYNAK: github.com/atomsprout/vphone-windows (puan 509.0)
def processes(details=False):
    """Enumerate names even when opening another user's process is denied."""
    class Entry(C.Structure):
        _fields_ = [("size", W.DWORD), ("usage", W.DWORD), ("pid", W.DWORD),
                    ("heap", SIZE), ("module", W.DWORD), ("threads", W.DWORD),
                    ("parent", W.DWORD), ("priority", C.c_long), ("flags", W.DWORD),
                    ("exe", W.WCHAR * 260)]
    snapshot = bind(k, "CreateToolhelp32Snapshot", W.HANDLE, W.DWORD, W.DWORD)
    first = bind(k, "Process32FirstW", W.BOOL, W.HANDLE, PTR)
    next_ = bind(k, "Process32NextW", W.BOOL, W.HANDLE, PTR)
    h = snapshot(2, 0)
    if h == PTR(-1).value:
        check(False)
    rows = []
    try:
        e = Entry(); e.size = C.sizeof(e)
        ok = first(h, C.byref(e))
        while ok:
            if e.exe.lower() == "qemu-system-aarch64.exe":
                rows.append(

# --------------------------------------------------------------------
# KAYNAK: github.com/atomsprout/vphone-windows (puan 509.0)
def qemu_pid():
    out = subprocess.run(["tasklist", "/FI", "IMAGENAME eq qemu-system-aarch64.exe", "/FO", "CSV", "/NH"],
                         capture_output=True, text=True).stdout
    m = re.search(r'"qemu-system-aarch64.exe","(\d+)"', out)
    if not m:
        sys.exit("QEMU is not running; start the phone first")
    return int(m.group(1))


def cpu_seconds(pid):
    k = ctypes.windll.kernel32
    k.OpenProcess.restype = wintypes.HANDLE
    h = k.OpenProcess(0x1000, False, pid)
    if not h:
        raise ctypes.WinError()
    t = [wintypes.FILETIME() for _ in range(4)]
    try:
        if not k.GetProcessTimes(wintypes.HANDLE(h), *[ctypes.byref(x) for x in t]):
            raise ctypes.WinError()
    finally:
        k.CloseHandle(wintypes.HANDLE(h))
    return sum(((x.dwHighDateTime << 32) | x.dwLowDateTime) for x in t[2:]) / 1e7


def cores_over(pid, seconds):
    a, t0 = cp

# --------------------------------------------------------------------
# KAYNAK: github.com/atomsprout/vphone-windows (puan 509.0)
def process(pid):
    cursor = None
    while True:
        r = vphoned.rpc('processes.list', {'cursor': cursor} if cursor else {})
        for p in r.get('processes', []):
            if p['pid'] == pid:
                return p
        cursor = r.get('next_cursor')
        if not cursor:
            return None


def shot(path):
    try:
        vphoned.main(['screenshot', path])
    except (RuntimeError, SystemExit):
        pass


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('ipa')
    ap.add_argument('--seconds', type=int, default=60)
    ap.add_argument('--tap', action='append', default=[])
    ap.add_argument('--out', default='.')
    ap.add_argument('--bundle')
    a = ap.parse_args()
    name = os.path.splitext(os.path.basename(a.ipa))[0]
    os.makedirs(a.out, exist_ok=True)
    res = {'ipa': os.path.basename(a.ipa), 'size': os.path.getsize(a.ipa)}

    gu

# --------------------------------------------------------------------
# KAYNAK: github.com/atomsprout/vphone-windows (puan 509.0)
def test_guest_paths_must_be_absolute_and_cannot_contain_nul(self):
        for key in ("VPHONE_GUEST_SYSTEM", "VPHONE_GUEST_XART", "VPHONE_GUEST_PREBOOT"):
            for value in ("", "relative", "/mnt\0suffix"):
                with self.subTest(key=key, value=value):
                    self.assertIn("error", self.connection(environment={key: value}))

    def test_shell_receives_quoted_paths_as_data_and_bound_target(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            marker = root / "injected"
            path = f"/mnt' ; touch {marker}; printf '$(id) `id`\nnext"
            executable = root / "sshfs stub"
            capture = root / "captured.json"
            executable.write_text(f"#!{sys.executable}\n"
                                  "import json, os, pathlib, sys\n"
                                  "record = d

# --------------------------------------------------------------------
# KAYNAK: github.com/atomsprout/vphone-windows (puan 509.0)
def test_ramdisk_uses_private_helper_and_preserves_remote_command(self):
        remote = "printf '%s' 'literal;$(touch PWNED)'"
        result = self.run_wrapper("ssh-ramdisk.sh", remote)
        self.assertEqual(result.returncode, 0, result.stderr)
        record = self.record()
        self.assertEqual(record["args"][-2:], ["root@vphone", remote])
        self.assertEqual(record["password"], "alpine\n")
        self.assertEqual(record["mode"], 0o700)
        self.assertEqual(record["parent_mode"], 0o700)
        helper = Path(record["askpass"])
        self.assertEqual(helper.parent.parent, self.tmp)
        self.assertFalse(helper.parent.exists())

    def test_ramdisk_ignores_a_desktop_askpass(self):
        # Fedora's openssh-askpass and KDE export SSH_ASKPASS system-wide; it would prompt on
        # screen instead of logging in to the ramdisk.
        desktop = self.tmp / "ks

# --------------------------------------------------------------------
# KAYNAK: github.com/y637f9qq2x/anti-analysis-seeker (puan 504.0)
def _check(cancelled: Optional[CancelCallback]) -> None:
    if cancelled is not None and cancelled():
        raise ScanCancelled("scan cancelled")


def _report(progress: Optional[ProgressCallback], text: str) -> None:
    if progress is not None:
        progress(text)


def _note(notes: Optional[List[str]], text: str) -> None:
    if notes is not None:
        notes.append(text)


def _architecture_name(bv: Any, function: Any = None) -> Optional[str]:
    """Name of the architecture of ``function`` (when given) or of ``bv``; ``None`` when unknown."""
    owner = function if function is not None else bv
    try:
        name = getattr(owner.arch, "name", None)
    except Exception:
        return None
    return name if isinstance(name, str) and name else None


def _is_x86(name: Optional[str]) -> bool:
    """True for the x86 family.  A view without a known architecture (raw data) is

# --------------------------------------------------------------------
# KAYNAK: github.com/y637f9qq2x/anti-analysis-seeker (puan 504.0)
def _decode_window(self, block: Any, low: int, high: int) -> Optional[List[Tuple[int, Any]]]:
        """Like :meth:`_decode_range`, but ``None`` when the block cannot be decoded directly
        (no usable architecture, or no instruction of the block contains the window start)."""
        start, end = max(low, block.start), min(high, block.end)
        if start >= end:
            return []
        try:
            arch = block.arch
            width = arch.max_instr_length
            found, address = block.get_instruction_containing_address(start)
        except Exception:
            return None
        if not found or not isinstance(address, int) or not isinstance(width, int) or width <= 0:
            return None
        decoded: List[Tuple[int, Any]] = []
        while address < end and len(decoded) < MAX_WINDOW:
            try:
                tokens, length = arch.get_instr

# --------------------------------------------------------------------
# KAYNAK: github.com/y637f9qq2x/anti-analysis-seeker (puan 504.0)
def _window_blocks(self, address: int, low: int, high: int, function_start: Optional[int]) -> List[Any]:
        """Blocks of the function containing ``address`` that intersect ``[low, high)``.

        Taking every block in the byte range (not only fall-through neighbours)
        also covers code reached by a branch, e.g. ``jne`` over a ``ret``.
        """
        owner = self._block_containing(address, function_start)
        if owner is None:
            return []
        function = getattr(owner, "function", None)
        if function is None:
            return [owner]
        starts, blocks = self._sorted_blocks(function)
        first = max(0, bisect.bisect_right(starts, low) - 1)
        last = bisect.bisect_left(starts, high)
        return [block for block in blocks[first:last] if block.end > low] or [owner]

    def _instructions_in(self, address: int, low: int, high: int

# --------------------------------------------------------------------
# KAYNAK: github.com/y637f9qq2x/anti-analysis-seeker (puan 504.0)
def build_snapshot(
    bv: Any,
    ruleset: RuleSet,
    function: Any = None,
    require_alignment: bool = True,
    progress: Optional[ProgressCallback] = None,
    cancelled: Optional[CancelCallback] = None,
    segment_reads: bool = True,
) -> Tuple[BinarySnapshot, List[str], Optional[List[Range]]]:
    """Collect everything the core scanner needs from ``bv``.

    ``segment_reads=False`` skips the x86 FS/GS read search (see :func:`collect_immediates`).
    """
    notes: List[str] = []
    index = InstructionIndex(bv)
    scope = function_ranges(function) if function is not None else None
    scope_start = getattr(function, "start", None) if function is not None else None

    _report(progress, "reading code")
    regions, region_notes = collect_code_regions(bv, scope)
    notes.extend(region_notes)
    _check(cancelled)

    _report(progress, "collecting strings")
    strings =

# --------------------------------------------------------------------
# KAYNAK: github.com/y637f9qq2x/anti-analysis-seeker (puan 504.0)
def _post_process(
    bv: Any,
    detections: Sequence[Detection],
    scope: Optional[Sequence[Range]],
    min_confidence: float,
    cancelled: Optional[CancelCallback] = None,
) -> List[Detection]:
    result: List[Detection] = []
    for count, detection in enumerate(detections):
        if count % 256 == 0:
            _check(cancelled)
        if detection.source == "string":
            if scope is not None:
                # Look at every reference: the one from the scanned function may come after many others.
                refs = _code_ref_addresses(bv, detection.offset, MAX_REFS_PER_SYMBOL)
                if not any(_in_ranges(address, scope) for address in refs):
                    continue
            elif not _code_ref_addresses(bv, detection.offset, 1):
                detection = dataclasses.replace(
                    detection,
                    confidence=dete

# --------------------------------------------------------------------
# KAYNAK: github.com/y637f9qq2x/anti-analysis-seeker (puan 504.0)
def scan_view(
    bv: Any,
    ruleset: Optional[RuleSet] = None,
    options: Optional[ScanOptions] = None,
    function: Any = None,
    require_alignment: bool = True,
    progress: Optional[ProgressCallback] = None,
    cancelled: Optional[CancelCallback] = None,
) -> ScanResult:
    """Scan a BinaryView (or only ``function``) and return the result.

    The limits of ``options`` count reported evidence only: they are applied after
    out-of-scope evidence was dropped and confidences were adjusted.

    The INSTRUCTION rules and the FS/GS read search describe x86 encodings: on
    another architecture they are skipped, and the notes say so.
    """
    rules = RuleSet.builtin() if ruleset is None else ruleset
    opts = ScanOptions() if options is None else options
    active = rules.filter(categories=opts.categories, min_severity=opts.min_severity)
    arch_notes: List[str] = []

# --------------------------------------------------------------------
# KAYNAK: github.com/vibheksoni/ferrox (puan 497.0)
def _process_output(self, result):
        """
        Filter build output, display errors, and save logs.

        Args:
            result: subprocess.CompletedProcess - The build result.
        """
        output = result.stderr or result.stdout

        if result.returncode == 0:
            exe_path = f"./target/{self.target}/release/ferrox.exe"
            if os.path.exists(exe_path):
                size = os.path.getsize(exe_path)
                print(f"Build succeeded: {exe_path} ({size / 1024 / 1024:.2f} MB)")
            else:
                print("Build succeeded.")
            return

        full_path = os.path.join(self.build_logs_dir, "full_build_output.txt")
        with open(full_path, "w", encoding="utf-8") as f:
            f.write(output)

        errors = self._extract_errors(output)
        if errors:
            print(f"Build failed with {len(errors)} error

# --------------------------------------------------------------------
# KAYNAK: github.com/vibheksoni/ferrox (puan 497.0)
def _scan_line(self, line, line_number, file_path):
        """
        Find unprotected string literals in a single line.

        Args:
            line: str - Source line to scan.
            line_number: int - Line number in file.
            file_path: str - Path to the file being scanned.
        """
        clean = self.RE_COMMENT.sub('', line)
        protected = self._ranges(self.RE_PROTECTED, clean)
        includes = [(m.start(1), m.end(1)) for m in self.RE_INCLUDE.finditer(clean)]

        for match in self.RE_STRING.finditer(clean):
            start = match.start()
            raw = match.group()

            if self._in_range(start, protected):
                continue
            if self._in_range(start, includes):
                continue
            if len(raw) <= 2:
                continue

            inner = raw[1:-1]
            if self._is_format_only(inner):

# --------------------------------------------------------------------
# KAYNAK: github.com/vibheksoni/ferrox (puan 497.0)
def scan_file(self, file_path):
        """
        Scan a single Rust file for unprotected strings.

        Args:
            file_path: str - Path to the .rs file.
        """
        try:
            with open(file_path, 'r', encoding='utf-8', errors='ignore') as f:
                for num, line in enumerate(f, 1):
                    self._scan_line(line, num, file_path)
        except Exception as e:
            print(f"Error scanning {file_path}: {e}")

    def scan_directory(self):
        """
        Walk the src directory and scan all .rs files.
        """
        src_dir = os.path.join(self.src_dir, "src")
        if not os.path.exists(src_dir):
            print(f"Source directory not found: {src_dir}")
            return

        for root, _, files in os.walk(src_dir):
            for f in files:
                if f.endswith('.rs'):
                    self.scan_file(o

# --------------------------------------------------------------------
# KAYNAK: github.com/vibheksoni/ferrox (puan 497.0)
def scan_directory(self):
        """
        Walk the src directory and scan all .rs files.
        """
        src_dir = os.path.join(self.src_dir, "src")
        if not os.path.exists(src_dir):
            print(f"Source directory not found: {src_dir}")
            return

        for root, _, files in os.walk(src_dir):
            for f in files:
                if f.endswith('.rs'):
                    self.scan_file(os.path.join(root, f))

    def report(self):
        """
        Print scan results grouped by file.

        Returns:
            int - Number of unprotected strings found.
        """
        if not self.findings:
            print("All strings protected.")
            return 0

        print(f"Found {len(self.findings)} unprotected strings")
        print("=" * 80)

        current_file = ""
        for r in sorted(self.findings, key=lambda x: (x.file_path, x.li

# --------------------------------------------------------------------
# KAYNAK: github.com/vibheksoni/ferrox (puan 497.0)
def scan_file(self, file_path):
        """
        Scan a single Rust file against all pattern categories.

        Args:
            file_path: Path - The .rs file to scan.
        """
        try:
            content = file_path.read_text(encoding="utf-8")
            rel = file_path.relative_to(self.source_dir)
        except Exception:
            return

        for category, patterns in SUSPICIOUS_PATTERNS.items():
            for pattern in patterns:
                matches = re.findall(pattern, content, re.IGNORECASE)
                if matches:
                    self.findings[category].append({
                        "file": str(rel),
                        "pattern": pattern,
                        "count": len(matches),
                    })
                    self.file_scores[str(rel)] += len(matches)
                    self.total_score += len(matches)

        f

# --------------------------------------------------------------------
# KAYNAK: github.com/vibheksoni/ferrox (puan 497.0)
def check_yara_rules(self):
        """
        Evaluate YARA-like combo rules across the entire source tree.

        Returns:
            list[dict] - Matched rules with severity.
        """
        combined = ""
        for rs in self.source_dir.rglob("*.rs"):
            try:
                combined += rs.read_text(encoding="utf-8") + "\n"
            except Exception:
                pass

        matches = []
        for name, rule in YARA_RULES.items():
            if "requires_all" in rule:
                if all(re.search(p, combined, re.IGNORECASE) for p in rule["requires_all"]):
                    matches.append({"rule": name, "description": rule["description"], "severity": "HIGH"})
            elif "requires_count" in rule:
                hit = sum(1 for p in rule["patterns"] if re.search(p, combined, re.IGNORECASE))
                if hit >= rule["requires_count"]:

# --------------------------------------------------------------------
# KAYNAK: github.com/au-ts/libvmm (puan 494.0)
def check_guest(self) -> None:
        if not any(r.kind == GuestMemoryKind.RAM for r in self.config.ram_regions):
            raise SubsystemBuildError(f"{self}: guest '{self.vm.name}' has no RAM")

    def generate_config_structs(self) -> list[ConfigStruct]:
        return [self.config.to_config_struct(target_file=self.vmm.prog_image)]

    # ------------------------------------------------------------------
    # Setting up a x86 guest
    # ------------------------------------------------------------------

    def _map_x86_tsc_boot_info_mr(self) -> None:
        mr = next(
            (m for m in self.sdf.mrs if m.name == X86_TSC_FREQ_BOOTINFO_MR_NAME), None
        )
        if mr is None:
            mr = MemoryRegion(
                self.sdf,
                X86_TSC_FREQ_BOOTINFO_MR_NAME,
                self.sdf.arch.default_page_size_bytes(),
                prefill_bootin

# --------------------------------------------------------------------
# KAYNAK: github.com/au-ts/libvmm (puan 494.0)
def _initrd_from_guest_dtb(self) -> tuple[int, int]:
        """The initrd that /chosen points Linux at."""
        assert self.guest_dtb is not None
        chosen = next(
            (n for n in self.guest_dtb.nodes.values() if n.path == "/chosen"), None
        )
        if chosen is None:
            raise ValueError("/chosen node does not exist")

        initrd_start_prop = self.guest_dtb.get_node_prop(chosen, "linux,initrd-start")
        start = (
            int.from_bytes(initrd_start_prop, byteorder="big")
            if initrd_start_prop is not None
            else None
        )

        initrd_end_prop = self.guest_dtb.get_node_prop(chosen, "linux,initrd-end")
        end = (
            int.from_bytes(initrd_end_prop, byteorder="big")
            if initrd_end_prop is not None
            else None
        )

        if start is None and end is None:
            raise

# --------------------------------------------------------------------
# KAYNAK: github.com/au-ts/libvmm (puan 494.0)
def _configure_from_guest_dtb(self, one_to_one_ram: bool) -> None:
        if self.sdf.arch.is_arm():
            self._configure_gic()

        assert self.guest_dtb is not None
        memory = self.guest_dtb.get_memory()
        if not memory:
            raise ValueError(f"Guest DTB for '{self.vm.name}' has no memory node")
        for gpa, size in memory:
            # The VMM sees guest RAM at vaddr == GPA, as the hand-written ARM VMMs did.
            self._add_ram(
                gpa, size, paddr=gpa if one_to_one_ram else None, vmm_vaddr=gpa
            )

        dtb_size = len(self.guest_dtb.fdt.as_bytearray())
        self._place_initrd_and_dtb(self._initrd_from_guest_dtb(), dtb_size)

    def _configure_gic(self) -> None:
        """Show the guest the host GIC's vCPU interface where it expects the CPU interface."""
        assert self.guest_dtb
        arch = self.sdf.a

# --------------------------------------------------------------------
# KAYNAK: github.com/au-ts/libvmm (puan 494.0)
def _check_gpa_range_free(self, gpa: int, size: int, what: str) -> None:
        """Raise if anything already claims part of [gpa, gpa + size) in the guest."""
        end = gpa + size
        for m in self.vm.maps:
            if _overlaps(gpa, end, m.vaddr, m.end_vaddr):
                raise ValueError(
                    f"{what} at [{gpa:#x}, {end:#x}) overlaps '{m.mr.name}' "
                    f"at [{m.vaddr:#x}, {m.end_vaddr:#x})"
                )
        for d in self.config.guest_dt_devices:
            if _overlaps(gpa, end, d.gpa_base, d.gpa_end):
                raise ValueError(
                    f"{what} at [{gpa:#x}, {end:#x}) overlaps the DT device "
                    f"at [{d.gpa_base:#x}, {d.gpa_end:#x})"
                )

    def _device_mr(self, paddr: int, size: int, name: str | None) -> MemoryRegion:
        """The uncached MR for [paddr, paddr + size),

# --------------------------------------------------------------------
# KAYNAK: github.com/au-ts/libvmm (puan 494.0)
def is_qemu(self):
        # TODO: x86_64_generic assumes QEMU for the moment.
        return self.board.startswith("qemu") or self.board.startswith("x86_64_generic")

    def pretty_name(self) -> str:
        return f"{self.test} for {self.example} on {self.board} ({self.config}, built with {self.build_system})"

    def backend(self, loader_img: Path) -> HardwareBackend:
        return self.backend_fn(self, loader_img)

    def loader_img(self) -> Path:
        return example_build_path(self) / "loader.img"

    async def run(self, backend: HardwareBackend) -> None:
        await self.test_fn(backend, self)

    def log_file_path(self, logs_dir: Path, now: datetime) -> Path:
        return (
            logs_dir
            / self.test
            / self.example
            / self.board
            / self.config
            / self.build_system
            / f"{now.strftime('%Y-%m-%

# --------------------------------------------------------------------
# KAYNAK: github.com/au-ts/libvmm (puan 494.0)
def filter_check(test: TestConfig):
        implies = lambda a, b: not a or b
        return all(
            [
                (test.test in filters.tests),
                (test.example in filters.examples),
                (test.board in filters.boards),
                (test.config in filters.configs),
                (test.build_system in filters.build_systems),
                (implies(filters.only_qemu is True, test.is_qemu())),
                (implies(filters.only_qemu is False, not test.is_qemu())),
            ]
        )

    return sorted(set(filter(filter_check, tests)))


def run_tests(tests: list[TestConfig]) -> None:
    parser = argparse.ArgumentParser(description="Run tests")

    filters = parser.add_argument_group(title="filters")
    filters.add_argument(
        "--tests", default={test.test for test in tests}, action=ArgparseActionList
    )
    filters.add_ar

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capev2 (puan 485.5)
def get_subprocess_status():
    """Return the subprocess status."""
    message = "Analysis status"
    with _STATE_LOCK:
        async_subprocess = state.get("async_subprocess")
        if async_subprocess is None:
            return json_success(message=message, status=str(state.get("status")), description=state.get("description"))
        exitcode = async_subprocess.poll()
        if exitcode is None or (sys.platform == "win32" and exitcode == 259):
            # Process is still running.
            state["status"] = Status.RUNNING
            return json_success(
                message=message,
                status=str(state.get("status")),
                description=state.get("description"),
                process_id=async_subprocess.pid,
            )
        # Process completed; reset async subprocess state.
        state["async_subprocess"] = None
        if exitcode == 0:

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capev2 (puan 485.5)
def run_subprocess(command_args, cwd, base64_encode, shell=False):
    """Execute the subprocess, wait for completion.

    Return the exitcode (returncode), the stdout, and the stderr.
    """
    p = subprocess.Popen(
        args=command_args,
        cwd=cwd,
        shell=shell,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    stdout, stderr = p.communicate()
    if base64_encode:
        stdout = base64.b64encode(stdout)
        stderr = base64.b64encode(stderr)
    return p.returncode, stdout, stderr


def background_subprocess(command_args, cwd, base64_encode, shell=False):
    """Run subprocess, wait for completion, then exit.

    This process must exit, so the parent process (agent) can find the exit status."""
    # TODO: return the stdout/stderr to the parent process.
    returncode, stdout, stderr = run_subprocess(command_args, cwd, base64_encode, s

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capev2 (puan 485.5)
def background_subprocess(command_args, cwd, base64_encode, shell=False):
    """Run subprocess, wait for completion, then exit.

    This process must exit, so the parent process (agent) can find the exit status."""
    # TODO: return the stdout/stderr to the parent process.
    returncode, stdout, stderr = run_subprocess(command_args, cwd, base64_encode, shell)
    sys.stdout.write(stdout.decode("ascii"))
    sys.stderr.write(stderr.decode("ascii"))
    sys.exit(returncode)


def spawn(args, cwd, base64_encode, shell=False):
    """Kick off a subprocess in the background."""
    with _STATE_LOCK:
        proc = subprocess.Popen(args, cwd=cwd, shell=shell)
        state["status"] = Status.RUNNING
        state["description"] = ""
        state["async_subprocess"] = proc
    return json_success("Successfully spawned command", process_id=proc.pid)


@app.route("/execpy", methods=["POST"])

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capev2 (puan 485.5)
def test_get_subprocess_259(self):
        mock_process_id = 999998
        mock_subprocess = mock.Mock(spec=subprocess.Popen)
        mock_subprocess.poll = mock.Mock(return_value=259)
        mock_subprocess.pid = mock_process_id
        with mock.patch.dict(agent.state, {"async_subprocess": mock_subprocess}):
            actual = agent.get_subprocess_status()
        assert actual.status_code == 200
        actual_json = json.loads(actual.json())
        assert actual_json["status"] == "running"
        assert actual_json["process_id"] == mock_process_id


@mock.patch("sys.platform", "linux")
class TestMutexAPILinux(unittest.TestCase):
    def test_post_mutex_linux(self):
        """Mutex POSTs are only supported on win32"""
        mutex = self.id()
        agent.request.form["mutex"] = mutex
        response = agent.post_mutex()
        assert isinstance(response, agent.jsonify)

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capev2 (puan 485.5)
def fake_replace(src, dst):
            calls["n"] += 1
            if calls["n"] == 1:
                raise OSError(errno.EXDEV, "Invalid cross-device link")
            return real_replace(src, dst)

        dest2 = tmp_path / "cross_dev.bin"
        spilled2 = agent._SpilledTempFile()
        src_name = spilled2.name
        spilled2.write(b"exdev-payload")
        monkeypatch.setattr(os, "replace", fake_replace)
        spilled2.move_to(str(dest2))
        spilled2.close()
        assert dest2.read_bytes() == b"exdev-payload"
        assert not os.path.exists(src_name)

    def test_terminal_put_not_clobbered_by_concurrent_get(self, monkeypatch):
        import threading

        in_poll = threading.Event()
        putter_started = threading.Event()
        put_done = threading.Event()
        errors = []

        class _RunningProc:
            pid = 9999

            def p

# --------------------------------------------------------------------
# KAYNAK: github.com/kevoreilly/capev2 (puan 485.5)
def monitor_new_processes(parent_pid, interval=0.25, options=None):
    """Continuously monitor for new child processes."""
    do_procdump = _is_procdump_enabled(options)
    root_pids = (parent_pid,) if isinstance(parent_pid, int) else tuple(parent_pid)
    known_processes = set()
    for root_pid in root_pids:
        known_processes.update(get_all_child_processes(root_pid))
    while True:
        current_processes = set()
        for root_pid in root_pids:
            current_processes.update(get_all_child_processes(root_pid))
        new_processes = current_processes - known_processes

        for pid in new_processes:
            log.info("New child process detected: %s", str(pid))
            if do_procdump:
                dump_memory(pid)
            add_pids(pid)  # Add the new process to PROCESS_LIST

        known_processes.update(new_processes)
        time.sleep(interval)

# --------------------------------------------------------------------
# KAYNAK: github.com/ahmedhabibmezni/shiftwise (puan 481.0)
def check_permission(resource: str, action: str):
    """
    Factory pour créer une dépendance de vérification de permission.

    Crée une fonction qui vérifie si l'utilisateur a une permission spécifique.

    Args:
        resource: Nom de la ressource (ex: "vms", "hypervisors")
        action: Action demandée (ex: "read", "create", "update", "delete")

    Returns:
        Fonction de dépendance FastAPI

    Raises:
        HTTPException 403: Si permission manquante

    Usage:
        @router.post("/vms")
        def create_vm(
            vm_data: VMCreate,
            current_user: Annotated[User, Depends(check_permission("vms", "create"))],
        ):
            # Seulement si l'utilisateur a la permission vms:create
    """

    def permission_checker(
            current_user: Annotated[User, Depends(get_current_user)],
    ) -> User:
        """Vérifie la permission pour l'u

# --------------------------------------------------------------------
# KAYNAK: github.com/ahmedhabibmezni/shiftwise (puan 481.0)
def permission_checker(
            current_user: Annotated[User, Depends(get_current_user)],
    ) -> User:
        """Vérifie la permission pour l'utilisateur actuel"""

        # Superuser a toutes les permissions
        if current_user.is_superuser:
            return current_user

        # Vérifier la permission
        if not current_user.has_permission(resource, action):
            raise HTTPException(
                status_code=status.HTTP_403_FORBIDDEN,
                detail=f"Permission manquante : {resource}:{action}"
            )

        return current_user

    return permission_checker



def get_current_user_tenant(
        current_user: Annotated[User, Depends(get_current_user)],
) -> str:
    """
    Récupère le tenant_id de l'utilisateur actuel.

    Utile pour filtrer automatiquement les requêtes par tenant.

    Args:
        current_user: Utilisateur authe

# --------------------------------------------------------------------
# KAYNAK: github.com/ahmedhabibmezni/shiftwise (puan 481.0)
def list_hypervisors(
        skip: Annotated[int, Query(ge=0, description="Nombre d'éléments à ignorer")] = 0,
        limit: Annotated[int, Query(ge=1, le=100, description="Nombre d'éléments à retourner")] = 50,
        hypervisor_type: Annotated[
            Optional[HypervisorType], Query(alias="type", description="Filtrer par type")] = None,
        status_filter: Annotated[
            Optional[HypervisorStatus], Query(alias="status", description="Filtrer par statut")] = None,
        is_active: Annotated[Optional[bool], Query(description="Filtrer par état actif/inactif")] = None,
        search: Annotated[Optional[str], Query(description="Rechercher par nom ou host")] = None,
        db: Annotated[Session, Depends(get_db)] = None,
        current_user: Annotated[User, Depends(check_permission(RESOURCE_HYPERVISORS, "read"))] = None
):
    """
    Liste tous les Hypervisors avec pag

# --------------------------------------------------------------------
# KAYNAK: github.com/ahmedhabibmezni/shiftwise (puan 481.0)
def create_hypervisor(
        hypervisor_data: HypervisorCreate,
        db: Annotated[Session, Depends(get_db)] = None,
        current_user: Annotated[User, Depends(check_permission(RESOURCE_HYPERVISORS, "create"))] = None
):
    """
    Crée un nouvel Hypervisor.

    **Permissions requises :** hypervisors:create

    ⚠️ Attention : Le mot de passe est stocké en clair pour le moment.
    TODO: Implémenter le chiffrement avec Fernet.
    """
    try:
        hypervisor = crud_hypervisor.create_hypervisor(
            db,
            data=hypervisor_data.model_dump(exclude_unset=True),
            tenant_id=current_user.tenant_id
        )
    except ValueError as e:
        raise HTTPException(
            status_code=status.HTTP_409_CONFLICT,
            detail=str(e)
        ) from None

    return HypervisorResponse.model_validate(hypervisor)


# -----------------------------------

# --------------------------------------------------------------------
# KAYNAK: github.com/ahmedhabibmezni/shiftwise (puan 481.0)
def get_hypervisors_stats(
        db: Annotated[Session, Depends(get_db)] = None,
        current_user: Annotated[User, Depends(check_permission(RESOURCE_HYPERVISORS, "read"))] = None
):
    """
    Statistiques globales des hypervisors.

    **Permissions requises :** hypervisors:read
    """
    tenant_id = None if current_user.is_superuser else current_user.tenant_id

    total = crud_hypervisor.get_hypervisors_count(db, tenant_id=tenant_id)
    active = crud_hypervisor.get_hypervisors_count(
        db, tenant_id=tenant_id, is_active=True
    )

    # Single GROUP BY per column instead of 10+7 individual COUNTs. Guards
    # against Postgres enum drift: if a Python-side enum value (e.g. OVIRT)
    # is missing from the DB enum, a per-value SELECT explodes with
    # InvalidTextRepresentation. The GROUP BY only returns values that
    # actually appear in rows, so the failure mode is

# --------------------------------------------------------------------
# KAYNAK: github.com/ahmedhabibmezni/shiftwise (puan 481.0)
def test_hypervisor_connection(
        test_data: HypervisorTestConnection,
        db: Annotated[Session, Depends(get_db)] = None,
        current_user: Annotated[User, Depends(check_permission(RESOURCE_HYPERVISORS, "create"))] = None
):
    """
    Teste la connexion à un hypervisor avant de le créer.

    **Permissions requises :** hypervisors:create

    Reuses the discovery service connectors to enumerate VMs on the source
    without persisting anything. VSPHERE / VMWARE_ESXi probe the host via
    pyVmomi like any other connector.
    """
    # Audit B21 — l'endpoint pilote une connexion sortante avec un hôte et
    # des credentials fournis par l'appelant : oracle de credential / SSRF.
    # On le throttle par utilisateur.
    if _test_connection_rate_limited(current_user.id):
        raise HTTPException(
            status_code=status.HTTP_429_TOO_MANY_REQUESTS,
            det

# --------------------------------------------------------------------
# KAYNAK: github.com/faycalbaklouti/qubes-os-security-lab (puan 472.5)
def check_body(body):
    n = len(body.encode('utf-8'))
    left = re.findall(r'<PROOF_URL>|<URL>|#PR\b|#ISSUE\b|\bperf2bm\b|e2e-k2', body)
    if n > MAX_BYTES or left:
        raise SystemExit(f'body check failed: {n} bytes, leftovers {left}')
    return n


def create_issue(title, body):
    q = '''mutation($repo: ID!, $title: String!, $body: String!, $type: ID!, $tpl: String!) {
      createIssue(input: {repositoryId: $repo, title: $title, body: $body,
                          issueTemplate: $tpl, issueTypeId: $type}) {
        issue { number url labels(first: 5) { nodes { name } } issueType { name } }
      }
    }'''
    return gql(q, {'repo': QI_REPO_ID, 'title': title, 'body': body, 'type': BUG_TYPE,
                 'tpl': ('Minor bug report (Markdown template)' if os.environ.get('QI_TEMPLATE') == 'minor'
                         else 'Bug report (Markdown template)')})['create

# --------------------------------------------------------------------
# KAYNAK: github.com/faycalbaklouti/qubes-os-security-lab (puan 472.5)
def check(body):
    left = re.findall(r'<PROOF_URL>|<PR_URL>|<ISSUE>|<SHA>|<URL>|\bperf2bm\b|e2e-k[0-9]', body)
    if left or len(body) > 65000 or not body.rstrip().endswith('Written with AI assistance.'):
        raise SystemExit(f'body check failed: {left}, {len(body)} chars')


def git(*args, cwd=None, env=None):
    return subprocess.run(['git', *args], cwd=cwd, env=env, check=True, capture_output=True, text=True).stdout.strip()


def i8():
    s = load()
    if 'i8' in s:
        print('already', s['i8']); return
    t = open(os.path.join(HERE, 'i8-issue.md')).read()
    m = re.match(r'Title: (.*)\n\n', t)
    title, body = m.group(1).strip(), t[m.end():].strip() + '\n'
    old_lead = ("Whole screen right after OK (11:09:06 UTC; the window has closed, and the rule listed below was saved at "
                "that moment), then the reopened window (11:09:16):")
    assert body.coun

# --------------------------------------------------------------------
# KAYNAK: github.com/faycalbaklouti/qubes-os-security-lab (puan 472.5)
def probe(data):
    if not shutil.which('ffprobe'):
        return {}
    p = subprocess.run(['ffprobe', '-v', 'error', '-select_streams', 'v:0', '-show_entries',
                        'stream=codec_name,pix_fmt,width,height', '-of', 'json', '-'],
                       input=data, capture_output=True, timeout=120)
    try:
        return json.loads(p.stdout)['streams'][0]
    except (ValueError, KeyError, IndexError):
        return {}


def video_checks(data, name, ext):
    """Warn about files that may not play everywhere or start slowly."""
    s = probe(data)
    codec, pix = s.get('codec_name'), s.get('pix_fmt')
    if ext == '.webm':
        if codec == 'av1':
            print(f'warning: {name}: AV1 does not play on Apple devices without a hardware decoder; use VP9',
                  file=sys.stderr)
        elif codec and codec not in ('vp9', 'vp8'):
            print(f'warn

# --------------------------------------------------------------------
# KAYNAK: github.com/faycalbaklouti/qubes-os-security-lab (puan 472.5)
def video_checks(data, name, ext):
    """Warn about files that may not play everywhere or start slowly."""
    s = probe(data)
    codec, pix = s.get('codec_name'), s.get('pix_fmt')
    if ext == '.webm':
        if codec == 'av1':
            print(f'warning: {name}: AV1 does not play on Apple devices without a hardware decoder; use VP9',
                  file=sys.stderr)
        elif codec and codec not in ('vp9', 'vp8'):
            print(f'warning: {name}: codec {codec}; use VP9', file=sys.stderr)
    else:
        print(f'note: {name}: prefer WebM/VP9 (open codec); MP4/H.264 is only a fallback', file=sys.stderr)
        off, order = 0, []
        while off + 8 <= len(data) and len(order) < 64:
            size = int.from_bytes(data[off:off + 4], 'big')
            if size == 1 and off + 16 <= len(data):
                size = int.from_bytes(data[off + 8:off + 16], 'big')

# --------------------------------------------------------------------
# KAYNAK: github.com/faycalbaklouti/qubes-os-security-lab (puan 472.5)
def build_query():
    parts = [
        "query {",
        "  rateLimit { cost remaining resetAt }",
    ]
    for idx, (kind, owner, repo, num) in enumerate(all_pr_specs()):
        alias = f"{kind}_{idx}"
        parts.append(
            f"""
  {alias}: repository(owner: "{owner}", name: "{repo}") {{
    pullRequest(number: {num}) {{
      number
      title
      state
      merged
      mergeable
      isDraft
      headRefOid
      milestone {{ title }}
      labels(first: 20) {{ nodes {{ name }} }}
      comments(last: 10) {{
        totalCount
        nodes {{ id databaseId updatedAt author {{ login }} body }}
      }}
      reviews(last: 15) {{
        totalCount
        nodes {{
          id databaseId state submittedAt author {{ login }} body
          comments(last: 30) {{
            nodes {{ id databaseId updatedAt path line author {{ login }} body }}
          }}

# --------------------------------------------------------------------
# KAYNAK: github.com/faycalbaklouti/qubes-os-security-lab (puan 472.5)
def fetch_snapshot(token):
    body = json.dumps({"query": QUERY}).encode("utf-8")
    req = urllib.request.Request(
        "https://api.github.com/graphql",
        data=body,
        method="POST",
        headers={
            "Authorization": f"Bearer {token}",
            "Content-Type": "application/json",
            "User-Agent": "qubes-os-security-lab-watcher",
        },
    )
    with urllib.request.urlopen(req, timeout=30) as resp:
        payload = json.loads(resp.read().decode("utf-8"))
    if "errors" in payload:
        raise RuntimeError(f"GraphQL errors: {payload['errors']}")
    data = payload["data"]

    snap = {
        "rateLimit": data.get("rateLimit"),
        "prs": {},
        "issues": {},
        "seclab": {"commitComments": [], "issues": {}, "prs": {}},
        "dynamic": {},
    }

    for idx, (kind, owner, repo, num) in enumerate(all_pr_specs()):

# --------------------------------------------------------------------
# KAYNAK: github.com/huoji120/awesome_anti_virus_engine (puan 469.5)
def hook_block(uc, address, size, user_data):
    print(">>> Tracing basic block at 0x%x, block size = 0x%x" %(address, size))


# callback for tracing instructions
def hook_code(uc, address, size, user_data):
    print(">>> Tracing instruction at 0x%x, instruction size = 0x%x" %(address, size))


# Test ARM
def test_arm():
    print("Emulate ARM code")
    try:
        # Initialize emulator in ARM mode
        mu = Uc(UC_ARCH_ARM, UC_MODE_ARM)

        # map 2MB memory for this emulation
        mu.mem_map(ADDRESS, 2 * 1024 * 1024)

        # write machine code to be emulated to memory
        mu.mem_write(ADDRESS, ARM_CODE)

        # initialize machine registers
        mu.reg_write(UC_ARM_REG_R0, 0x1234)
        mu.reg_write(UC_ARM_REG_R2, 0x6789)
        mu.reg_write(UC_ARM_REG_R3, 0x3333)
        mu.reg_write(UC_ARM_REG_APSR, 0xFFFFFFFF) #All application flags turned on

# --------------------------------------------------------------------
# KAYNAK: github.com/huoji120/awesome_anti_virus_engine (puan 469.5)
def hook_code(uc, address, size, user_data):
    print(">>> Tracing instruction at 0x%x, instruction size = 0x%x" %(address, size))


# Test ARM
def test_arm():
    print("Emulate ARM code")
    try:
        # Initialize emulator in ARM mode
        mu = Uc(UC_ARCH_ARM, UC_MODE_ARM)

        # map 2MB memory for this emulation
        mu.mem_map(ADDRESS, 2 * 1024 * 1024)

        # write machine code to be emulated to memory
        mu.mem_write(ADDRESS, ARM_CODE)

        # initialize machine registers
        mu.reg_write(UC_ARM_REG_R0, 0x1234)
        mu.reg_write(UC_ARM_REG_R2, 0x6789)
        mu.reg_write(UC_ARM_REG_R3, 0x3333)
        mu.reg_write(UC_ARM_REG_APSR, 0xFFFFFFFF) #All application flags turned on
   
        # tracing all basic blocks with customized callback
        mu.hook_add(UC_HOOK_BLOCK, hook_block)

        # tracing one instruction at ADDRESS with customized cal

# --------------------------------------------------------------------
# KAYNAK: github.com/huoji120/awesome_anti_virus_engine (puan 469.5)
def hook_block(uc, address, size, user_data):
    print(">>> Tracing basic block at 0x%x, block size = 0x%x" %(address, size))


# callback for tracing instructions
def hook_code(uc, address, size, user_data):
    print(">>> Tracing instruction at 0x%x, instruction size = 0x%x" %(address, size))


# Test ARM64
def test_arm64():
    print("Emulate ARM64 code")
    try:
        # Initialize emulator in ARM mode
        mu = Uc(UC_ARCH_ARM64, UC_MODE_ARM)

        # map 2MB memory for this emulation
        mu.mem_map(ADDRESS, 2 * 1024 * 1024)

        # write machine code to be emulated to memory
        mu.mem_write(ADDRESS, ARM64_CODE)

        # initialize machine registers
        mu.reg_write(UC_ARM64_REG_X11, 0x12345678)
        mu.reg_write(UC_ARM64_REG_X13, 0x10008)
        mu.reg_write(UC_ARM64_REG_X15, 0x33)

        # tracing all basic blocks with customized callback
        mu.

# --------------------------------------------------------------------
# KAYNAK: github.com/huoji120/awesome_anti_virus_engine (puan 469.5)
def hook_code(uc, address, size, user_data):
    print(">>> Tracing instruction at 0x%x, instruction size = 0x%x" %(address, size))


# Test ARM64
def test_arm64():
    print("Emulate ARM64 code")
    try:
        # Initialize emulator in ARM mode
        mu = Uc(UC_ARCH_ARM64, UC_MODE_ARM)

        # map 2MB memory for this emulation
        mu.mem_map(ADDRESS, 2 * 1024 * 1024)

        # write machine code to be emulated to memory
        mu.mem_write(ADDRESS, ARM64_CODE)

        # initialize machine registers
        mu.reg_write(UC_ARM64_REG_X11, 0x12345678)
        mu.reg_write(UC_ARM64_REG_X13, 0x10008)
        mu.reg_write(UC_ARM64_REG_X15, 0x33)

        # tracing all basic blocks with customized callback
        mu.hook_add(UC_HOOK_BLOCK, hook_block)

        # tracing one instruction at ADDRESS with customized callback
        mu.hook_add(UC_HOOK_CODE, hook_code, begin=ADDRESS

# --------------------------------------------------------------------
# KAYNAK: github.com/huoji120/awesome_anti_virus_engine (puan 469.5)
def hook_block(uc, address, size, user_data):
    print(">>> Tracing basic block at 0x%x, block size = 0x%x" %(address, size))


# callback for tracing instructions
def hook_code(uc, address, size, user_data):
    print(">>> Tracing instruction at 0x%x, instruction size = 0x%x" %(address, size))


# Test ARM64
def test_arm64():
    print("Emulate ARM64 Big-Endian code")
    try:
        # Initialize emulator in ARM mode
        mu = Uc(UC_ARCH_ARM64, UC_MODE_ARM | UC_MODE_BIG_ENDIAN)

        # map 2MB memory for this emulation
        mu.mem_map(ADDRESS, 2 * 1024 * 1024)

        # write machine code to be emulated to memory
        mu.mem_write(ADDRESS, ARM64_CODE)

        # initialize machine registers
        mu.reg_write(UC_ARM64_REG_X11, 0x12345678)
        mu.reg_write(UC_ARM64_REG_X13, 0x10008)
        mu.reg_write(UC_ARM64_REG_X15, 0x33)

        # tracing all basic blocks with

# --------------------------------------------------------------------
# KAYNAK: github.com/huoji120/awesome_anti_virus_engine (puan 469.5)
def hook_code(uc, address, size, user_data):
    print(">>> Tracing instruction at 0x%x, instruction size = 0x%x" %(address, size))


# Test ARM64
def test_arm64():
    print("Emulate ARM64 Big-Endian code")
    try:
        # Initialize emulator in ARM mode
        mu = Uc(UC_ARCH_ARM64, UC_MODE_ARM | UC_MODE_BIG_ENDIAN)

        # map 2MB memory for this emulation
        mu.mem_map(ADDRESS, 2 * 1024 * 1024)

        # write machine code to be emulated to memory
        mu.mem_write(ADDRESS, ARM64_CODE)

        # initialize machine registers
        mu.reg_write(UC_ARM64_REG_X11, 0x12345678)
        mu.reg_write(UC_ARM64_REG_X13, 0x10008)
        mu.reg_write(UC_ARM64_REG_X15, 0x33)

        # tracing all basic blocks with customized callback
        mu.hook_add(UC_HOOK_BLOCK, hook_block)

        # tracing all instructions with customized callback
        mu.hook_add(UC_HOOK_CODE, ho

# --------------------------------------------------------------------
# KAYNAK: github.com/syswonder/hvisor (puan 469.5)
def board_run_check(
    term: Terminal,
    command: str,
    *,
    timeout: float = 30.0,
) -> str:
    rc, output = board_run(term, command, timeout=timeout)
    if rc != 0:
        raise TerminalCommandError(
            f"command failed with rc={rc}: {command}\n{output.strip()}"
        )
    return output


def board_run_retry(
    term: Terminal,
    command: str,
    timeout: float,
    *,
    retries: int = 1,
    check_exit: bool = False,
) -> tuple[int, str]:
    last_exc: TerminalTimeoutError | None = None
    for attempt in range(retries + 1):
        if attempt > 0:
            time.sleep(3.0)
        try:
            rc, output = board_run(term, command, timeout=timeout)
            if check_exit and rc != 0:
                raise TerminalCommandError(
                    f"command failed with rc={rc}: {command}\n{output.strip()}"
                )
            return rc,

# --------------------------------------------------------------------
# KAYNAK: github.com/syswonder/hvisor (puan 469.5)
def check_login_tools(cfg: dict[str, Any], term: Terminal) -> None:
    tools = cfg.get("login_tools") or LOGIN_TOOLS_DEFAULT
    missing: list[str] = []
    for tool in tools:
        name = str(tool)
        rc, _ = board_run(
            term,
            f"command -v {shlex.quote(name)} >/dev/null",
            timeout=15.0,
        )
        if rc != 0:
            missing.append(name)
    if missing:
        print(f"[login] WARNING: missing required tools: {missing}", flush=True)
        raise SystemExit(1)
    print(f"[login] all required tools available ({len(tools)})", flush=True)


def netmask_prefix(netmask: str) -> int:
    try:
        return sum(bin(int(part)).count("1") for part in netmask.split("."))
    except (ValueError, AttributeError):
        return 24


def board_ssh_host(cfg: dict[str, Any]) -> str:
    return f"{cfg['host_user']}@{cfg['host_ip']}"


def board_pat

# --------------------------------------------------------------------
# KAYNAK: github.com/syswonder/hvisor (puan 469.5)
def probe_board_ssh(cfg: dict[str, Any], term: Terminal) -> None:
    export_board_ssh_env(cfg, term)
    host_user = cfg["host_user"]
    host_ip = cfg["host_ip"]
    connect_timeout = int(cfg.get("ssh_connect_timeout", 60))
    board_limit = connect_timeout + 15
    probe_rc, probe_out = board_run(
        term,
        f"timeout {board_limit} ssh $CI_SSH_OPTS $CI_SSH_HOST true </dev/null",
        timeout=float(board_limit + 30),
    )
    if probe_rc == 0:
        print("[network] ssh to CI host ok", flush=True)
        return
    _, pub_out = board_run(
        term,
        "cat ~/.ssh/id_ed25519.pub 2>/dev/null || true",
        timeout=15.0,
    )
    if not board_pubkey_from_output(pub_out):
        _, pub_out2 = board_run(
            term, "cat ~/.ssh/id_rsa.pub 2>/dev/null || true", timeout=15.0
        )
        pub_out = pub_out + pub_out2
    pubkey = board_pubkey_from_out

# --------------------------------------------------------------------
# KAYNAK: github.com/syswonder/hvisor (puan 469.5)
def snapshot(
    proc_root: Path = Path("/proc"),
    cgroup_root: Path = Path("/sys/fs/cgroup"),
    *,
    details: bool = False,
) -> dict[str, Any]:
    mem = read_meminfo(proc_root / "meminfo")
    group = cgroup_memory(proc_root, cgroup_root)
    available = mem["MemAvailable"] // 1024
    effective = (
        min(available, group["cgroup_headroom_mib"])
        if (group.get("cgroup_headroom_mib") is not None)
        else available
    )
    result = {
        "timestamp": utc_now(),
        "monotonic": time.monotonic(),
        "mem_total_mib": mem["MemTotal"] // 1024,
        "mem_available_mib": available,
        "effective_available_mib": effective,
        "swap_used_mib": (
            (mem["SwapTotal"] - mem["SwapFree"]) // 1024
            if "SwapTotal" in mem and "SwapFree" in mem
            else None
        ),
        **group,
    }
    if details:
        result

# --------------------------------------------------------------------
# KAYNAK: github.com/syswonder/hvisor (puan 469.5)
def wait_qemu_socket(path: str, timeout: float = 30.0) -> None:
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if Path(path).exists():
            try:
                sock = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
                sock.settimeout(0.5)
                sock.connect(path)
                sock.close()
                return
            except OSError:
                pass
        time.sleep(0.2)
    raise SystemExit(f"qemu socket not ready: {path}")


def terminate_managed_process(cfg: dict[str, Any]) -> None:
    proc = cfg.get("_managed_proc")
    if proc is None or proc.poll() is not None:
        return
    try:
        os.killpg(proc.pid, signal.SIGTERM)
    except ProcessLookupError:
        return
    try:
        proc.wait(timeout=5.0)
    except subprocess.TimeoutExpired:
        try:
            os.killpg(proc.pid

# --------------------------------------------------------------------
# KAYNAK: github.com/syswonder/hvisor (puan 469.5)
def terminate_managed_process(cfg: dict[str, Any]) -> None:
    proc = cfg.get("_managed_proc")
    if proc is None or proc.poll() is not None:
        return
    try:
        os.killpg(proc.pid, signal.SIGTERM)
    except ProcessLookupError:
        return
    try:
        proc.wait(timeout=5.0)
    except subprocess.TimeoutExpired:
        try:
            os.killpg(proc.pid, signal.SIGKILL)
        except ProcessLookupError:
            pass


def zone_list_shows_running(output: str, zone_name: str = "linux2") -> None:
    """hvisor-tool zone list returns zone count as exit code; validate output instead."""
    for line in output.splitlines():
        columns = [column.strip() for column in line.strip().strip("|").split("|")]
        if len(columns) == 4 and columns[2] == zone_name and columns[3] == "running":
            return
    raise TerminalCommandError(
        f"zone list miss

# --------------------------------------------------------------------
# KAYNAK: github.com/microsoft/mu_tiano_platforms (puan 458.5)
def GetPlatformDscAndConfig(self) -> tuple:
        ''' If a platform desires to provide its DSC then Policy 4 will evaluate if
        any of the changes will be built in the dsc.

        The tuple should be (<workspace relative path to dsc file>, <input dictionary of dsc key value pairs>)
        '''
        return ("QemuArmVirtPkg/QemuArmVirtPkg.dsc", {})

    def GetName(self):
        return "QemuArmVirt"

    def GetPackagesPath(self):
        ''' Return a list of paths that should be mapped as edk2 PackagesPath '''
        return CommonPlatform.PackagesPath

    # ####################################################################################### #
    #                         Actual Configuration for Platform Build                         #
    # ####################################################################################### #
class PlatformBui

# --------------------------------------------------------------------
# KAYNAK: github.com/microsoft/mu_tiano_platforms (puan 458.5)
def PatchRegion(self, fdfile, mainStart, size, srcfile):
        src_size = os.stat(srcfile).st_size
        if src_size > size:
            logging.error("Source file size is larger than the target region")
            return -1

        with open(fdfile, "r+b") as fd, open(srcfile, "rb") as src:
            fd.seek(mainStart)
            patchImage = src.read(size)
            fd.seek(mainStart)
            fd.write(patchImage)
        return 0

    #
    # Update the transfer list checksum after patching content within a TL package.
    # The transfer list header has checksum at offset 4, and the checksum covers
    # all bytes from the TL base to the end of the used size.
    #
    def UpdateTransferListChecksum(self, file_name, tl_offset):
        """
        Update the transfer list checksum in a fip.bin file.

        Args:
            file_name: Path to

# --------------------------------------------------------------------
# KAYNAK: github.com/microsoft/mu_tiano_platforms (puan 458.5)
def UpdateTransferListChecksum(self, file_name, tl_offset):
        """
        Update the transfer list checksum in a fip.bin file.

        Args:
            file_name: Path to the fip.bin file
            tl_offset: Offset of the transfer list header in the file

        Reference: Silicon/Arm/TFA/include/lib/transfer_list.h
        The transfer_list_header struct layout:
            uint32_t signature;   // offset 0, size 4
            uint8_t  checksum;    // offset 4, size 1
            uint8_t  version;     // offset 5, size 1
            uint8_t  hdr_size;    // offset 6, size 1
            uint8_t  alignment;   // offset 7, size 1
            uint32_t size;        // offset 8, size 4 (TL header + all TEs)
            uint32_t max_size;    // offset 12, size 4
            uint32_t flags;       // offset 16, size 4
            uint32_t reserved;    // offset

# --------------------------------------------------------------------
# KAYNAK: github.com/microsoft/mu_tiano_platforms (puan 458.5)
def PatchSecurePartitions(self, op_tfa):
        """
        Copy fip.bin to a working directory and patch secure partition images into it.

        This function:
        1. Copies fip.bin from op_tfa to a working directory to avoid modifying originals
        2. Loads the FIP blob manifest to find blob offsets by UUID
        3. Iterates through the SP layout and patches each SP image at the correct offset
        4. Updates transfer list checksums for tl_pkg packages

        Args:
            op_tfa: Path to the TF-A output directory containing fip.bin and fip_blob_manifest.json

        Returns:
            Path to the patched working fip.bin on success, None on failure
        """
        # Copy fip.bin to the build output directory to avoid modifying the original files.
        # This way we don't accidentally corrupt the extdep files on subsequent runs.

# --------------------------------------------------------------------
# KAYNAK: github.com/microsoft/mu_tiano_platforms (puan 458.5)
def QueryQemuVersion(exec):
        if exec is None:
            return None

        result = io.StringIO()
        ret = utility_functions.RunCmd(exec, "--version", outstream=result)
        if ret != 0:
            return None

        # expected version string will be "QEMU emulator version maj.min.rev"
        res = result.getvalue()
        ver_str = re.search(r'version\s*([\d.]+)', res).group(1)

        return ver_str.split('.')


    @staticmethod
    def StartSwTpm(tpm_dir, tpm_sock):
        """Starts the swtpm emulator and returns its Popen handle.

        swtpm is a long-lived daemon, so it is launched directly with Popen
        (rather than a blocking helper run in a thread) to keep a handle for
        explicit teardown.
        """
        cmd = [
            "swtpm", "socket",
            "--tpmstate", f"dir={tpm_dir}",
            "--ctr

# --------------------------------------------------------------------
# KAYNAK: github.com/microsoft/mu_tiano_platforms (puan 458.5)
def GetPlatformDscAndConfig(self) -> tuple:
        ''' If a platform desires to provide its DSC then Policy 4 will evaluate if
        any of the changes will be built in the dsc.

        The tuple should be (<workspace relative path to dsc file>, <input dictionary of dsc key value pairs>)
        '''
        dsc = CommonPlatform.GetDscName(",".join(self.ActualArchitectures))
        return (f"QemuQ35Pkg/{dsc}", {})

    def GetName(self):
        return "QemuQ35"

    def GetPackagesPath(self):
        ''' Return a list of paths that should be mapped as edk2 PackagesPath '''
        return CommonPlatform.PackagesPath

    # ####################################################################################### #
    #                         Actual Configuration for Platform Build                         #
    # ###################################################

# --------------------------------------------------------------------
# KAYNAK: github.com/tomasmark79/nixberry (puan 457.0)
def process_identity(pid):
    text = Path('/proc/' + str(pid) + '/stat').read_text()
    fields = text[text.rfind(')') + 2:].split()
    if fields[0] == 'Z':
        raise ProcessLookupError
    return {'pid': pid, 'startTicks': int(fields[19]),
            'bootId': Path('/proc/sys/kernel/random/boot_id').read_text().strip()}


def valid_attempt(value, target):
    if value is None:
        return None
    integers = ['startedAt', 'pid', 'startTicks']
    allowed = {'schemaVersion', 'target', 'operationId', 'state', 'startedAt', 'finishedAt',
               'durationSeconds', 'pid', 'startTicks', 'bootId', 'lastSucceededAt', 'errorCode'}
    if (not isinstance(value, dict) or set(value) - allowed
            or value.get('schemaVersion') != 1 or value.get('target') != target
            or value.get('state') not in ['running', 'succeeded', 'failed']
            or not isinstance(value.

# --------------------------------------------------------------------
# KAYNAK: github.com/tomasmark79/nixberry (puan 457.0)
def check(recipe, target, settings, inventory_call, apply=False):
    directory = state_directory(recipe, target, settings['repository'])
    attempt = None; previous = None; invalid = False
    try:
        attempt = valid_attempt(load(directory, 'last-run.json'), target)
        previous = load(directory, 'latest.json')
        if previous and (previous.get('schemaVersion') != 1 or previous.get('target') != target):
            raise ValueError
    except (OSError, ValueError, TypeError):
        invalid = True
    inventory = None; error = None
    try:
        inventory = inventory_call()
    except (OSError, RuntimeError, ValueError, subprocess.SubprocessError) as failure:
        error = getattr(failure, 'backup_code', 'inventory_unavailable')
    report = evaluate(target, settings['monitor'], inventory, attempt, previous, error)
    if invalid:
        report.update(status='failed

# --------------------------------------------------------------------
# KAYNAK: github.com/tomasmark79/nixberry (puan 457.0)
def snapshot(self):
        if self.case.get("manual"):
            result = live_status(self.case["targetSpec"])
            self.case["operatorState"] = result
            self.save()
            return result
        data = json.loads(self.cli("status", self.case["target"], "--json")[1])
        return data[self.case["target"]]

    def fresh_recipe(self, *, offline=False):
        self.work = self.folder / "recipe"
        shutil.copytree(self.recipe, self.work, symlinks=True,
                        ignore=shutil.ignore_patterns("__pycache__", "result*", ".git", ".direnv"))
        self.ensure_libvirt_host_alias()
        overrides = self.settings.get("hostOverrides", {})
        if overrides:
            host_file = self.work / "hosts.local.nix"
            if not host_file.exists():
                host_file.write_text("{}\n")
            host_file.rename(self.work / "hosts-ba

# --------------------------------------------------------------------
# KAYNAK: github.com/tomasmark79/nixberry (puan 457.0)
def guest(self, script, **kwargs):
        # OpenSSH joins remote command arguments; send one complete shell program
        # so sh -c quoting is preserved.
        return self.cli("ssh", self.case["target"], "--", "set -eu; " + script, **kwargs)

    def wait_off(self):
        target = self.case.get("targetSpec", {})
        if target.get("backend") in ("proxmox", "virtualbox", "vmware"):
            wait_stopped(target)
            return
        deadline = time.monotonic() + 120
        while time.monotonic() < deadline:
            state = self.snapshot()["state"]
            if state == "shut off":
                return
            if state != "running":
                raise RuntimeError(_("The VM entered an unexpected state during shutdown."))
            time.sleep(2)
        raise RuntimeError(_("The VM did not shut down gracefully; the next step was stopped."))

    def

# --------------------------------------------------------------------
# KAYNAK: github.com/tomasmark79/nixberry (puan 457.0)
def checks(self):
        name = self.case["target"]
        commands = [("status", name, "--json"), ("verify", name, "--json"), ("doctor", name, "--json")]
        if not self.case.get("manual"):
            commands.insert(1, ("probe", name))
        for args in commands:
            self.cli(*args)
        self.guest("test -d /sys/firmware/efi; ! mountpoint -q /iso; ip -4 route; "
                   "getent hosts cache.nixos.org; curl -fsS --max-time 20 https://cache.nixos.org/nix-cache-info")
        if self.case["group"] == "NET":
            expected = self.settings["networks"][self.case["host"]]
            addresses = json.loads(self.guest("ip -j -4 address show scope global")[1])
            routes = json.loads(self.guest("ip -j -4 route show default")[1])
            dns = self.guest("if systemctl is-active --quiet systemd-resolved; then resolvectl dns; "

# --------------------------------------------------------------------
# KAYNAK: github.com/tomasmark79/nixberry (puan 457.0)
def libvirt_disk_path(self):
        spec = self.case["targetSpec"].get("spec", {})
        directory = spec.get("storageDirectory")
        volume = spec.get("volume") or (spec.get("name", "") + ".qcow2" if spec.get("name") else "")
        return Path(directory) / volume if directory and volume else None

    def libvirt_disk_has_parent_symlink(self):
        disk = self.libvirt_disk_path()
        return bool(disk and any(parent.is_symlink() for parent in disk.parents))

    def ensure_libvirt_disk_readable(self):
        disk = self.libvirt_disk_path()
        if not disk or disk.is_symlink() or not disk.is_file() or os.access(disk, os.R_OK):
            return
        spec = self.case["targetSpec"].get("spec", {})
        name = spec.get("name", "")
        if not (name.startswith("vm-demo-test-") or name.startswith("nixberry-vm-demo-test-")):
            return
        domain =

# --------------------------------------------------------------------
# KAYNAK: github.com/zero-tang/noirvisor (puan 456.0)
def do_check():
	old_ev=os.environ
	os.environ["AR_x86_64-unknown-uefi"]="llvm-ar"
	os.environ["CC_x86_64-unknown-uefi"]="clang-cl"
	os.environ["CFLAGS_x86_64-unknown-uefi"]="/GS- --target=x86_64-pc-windows-msvc -mno-sse -gcodeview"
	subprocess.run(["cargo","audit"])
	subprocess.run(["cargo","clippy","--target","x86_64-unknown-uefi","--package","nvcore","--package","loadefi","--package","cvsched"])
	subprocess.run(["cargo","clippy","--target","x86_64-pc-windows-msvc","--package","cvsched"])
	subprocess.run(["cargo","clippy","--package","cvmock","--all-targets"])
	subprocess.run(["cargo","fmt","--check"])
	os.environ=old_ev

def do_clean():
	subprocess.run(["cargo","clean"])
	shutil.rmtree("bin")

def do_test():
	subprocess.run(["cargo","test","--package","cvsched","--package","htable"])

def main():
	action="build"
	known_actions={"build","check","clean","test"}
	if len(sys.argv)>1 and s

# --------------------------------------------------------------------
# KAYNAK: github.com/zero-tang/noirvisor (puan 456.0)
def receive_debugcon():
				while qemu_process.poll() is None:
					try:
						with socket.create_connection(("127.0.0.1",PORT),timeout=0.1) as connection:
							connection.settimeout(None)
							while True:
								data=connection.recv(4096)
								if not data:
									break
								debugcon_output.append(data)
						return
					except (ConnectionRefusedError, TimeoutError):
						continue
			qemu_process=subprocess.Popen(cmd_list,stdout=subprocess.PIPE)
			debugcon_thread=threading.Thread(target=receive_debugcon)
			debugcon_thread.start()
			serial,_=qemu_process.communicate()
			debugcon_thread.join()
			sys.stdout.flush()
			serial=serial.decode(errors="replace")
			debugcon=b"".join(debugcon_output).decode(errors="replace")
			sys.stdout.write(serial)
			sys.stdout.write(debugcon)
			# Check the outputs.
			# Check if the system subversion completes. Also checks the CI-fault

# --------------------------------------------------------------------
# KAYNAK: github.com/zero-tang/noirvisor (puan 456.0)
def check_kernel(console,password):
	"""Check the guest kernel's log and taint flags. Return a list of problems, which is empty if nothing is wrong."""
	# kirk only counts test results. Hypervisor bugs often show up as kernel warnings while the tests still pass.
	problems=[]
	taint_text=run_command(console,"cat /proc/sys/kernel/tainted",60,password).strip()
	try:
		taint=int(taint_text)
	except ValueError:
		return ["Failed to read the taint flags of the kernel (\"{}\").".format(taint_text)]
	for bit,flag,description in BAD_TAINT_FLAGS:
		if taint&(1<<bit):
			problems.append("The kernel is tainted with {} ({}).".format(flag,description))
	# Only the messages with warning or higher level are needed.
	# Read them from the journal rather than the kernel's ring buffer: some tests (e.g.: kmsg01) clear the ring buffer.
	log=run_command(console,"sudo journalctl -k -b -p warning --no-pager -o s

# --------------------------------------------------------------------
# KAYNAK: github.com/zero-tang/noirvisor (puan 456.0)
def check_results(output):
	"""Check kirk's final summary. Return a list of problems, which is empty if all tests passed."""
	# kirk exits with zero even if tests fail, so the counts in the summary must be checked.
	m=None
	for m in re.finditer(r"^\s*TEST SUMMARY\b",output,re.MULTILINE):
		pass
	if m is None:
		return ["kirk did not print the test summary."]
	summary=output[m.end():]
	problems=[]
	for name in ["Failed","Broken"]:
		count=re.search(r"^\s*{}:\s*(\d+)\s*$".format(name),summary,re.MULTILINE)
		if count is None:
			problems.append("The \"{}\" count is missing from the test summary.".format(name))
		elif int(count.group(1))>0:
			problems.append("{} {} test(s).".format(count.group(1),name.lower()))
	return problems

if __name__=="__main__":
	# The guest prints characters (e.g.: box-drawing characters) that the console's code page may not encode.
	sys.stdout.reconfigure(errors=

# --------------------------------------------------------------------
# KAYNAK: github.com/zero-tang/noirvisor (puan 456.0)
def abort_check():
		if qemu_process.poll() is not None:
			return "QEMU exited unexpectedly with code {}!".format(qemu_process.returncode)
		try:
			with open(debugcon_log_path,"r",errors="replace") as f:
				dcon=f.read()
		except OSError:
			return None
		for marker in ["panic","Host is not expecting"]:
			if marker in dcon:
				return "NoirVisor reported a failure (\"{}\")! See {}.".format(marker,debugcon_log_path)
		return None
	succeeded=False
	summary=None
	ltp_problems=None
	kernel_problems=None
	serial_log=open(serial_log_path,"w",encoding="utf-8",errors="replace")
	console=None
	try:
		console=SerialConsole(port,serial_log,echo,abort_check)
		start=time.monotonic()
		# NoirVisor's prompts and boot selection time out on their own.
		# GRUB's menu is answered with Enter so that it does not wait.
		login_deadline=start+boot_timeout
		while True:
			i,_,_=console.expect([r"Press e

# --------------------------------------------------------------------
# KAYNAK: github.com/firecracker-microvm/firecracker (puan 448.0)
def ci_artifacts_change_mode(changed_files):
    """
    Determine whether a PR touches the source files that define the CI guest
    artifacts (guest kernels and rootfs), and which half is affected.

    Returns one of:
    - "all":     resources/rebuild.sh changed (it builds both halves), or both
                 the rootfs and the kernel sources changed
    - "rootfs":  only rootfs sources changed
    - "kernels": only guest-kernel sources changed (guest_configs or patches)
    - None:      no CI-artifact source files changed
    """
    rootfs_changed = False
    kernel_changed = False
    rebuild_all = False
    for f in changed_files:
        parts = f.parts
        if f.name == "rebuild.sh" and parts[0] == "resources":
            # rebuild.sh drives both the rootfs and the kernel builds.
            rebuild_all = True
        elif len(parts) >= 2 and parts[0] == "resources" and p

# --------------------------------------------------------------------
# KAYNAK: github.com/firecracker-microvm/firecracker (puan 448.0)
def devtool_download_artifacts(self, artifacts):
        """Generate a `devtool download_ci_artifacts` command"""
        parts = ["./tools/devtool -y download_ci_artifacts"]
        parts += artifacts
        return " ".join(parts)

    def devtool_test(self, devtool_opts=None, pytest_opts=None):
        """Generate a `devtool test` command"""
        cmds = []
        parts = ["./tools/devtool -y test"]
        if self.shared_build is not None:
            parts.append("--no-build")
        if self.artifacts is not None:
            parts.append(f"--artifacts '{self.artifacts}'")
        if devtool_opts:
            parts.append(devtool_opts)
        parts.append("--")
        if self.binary_dir is not None:
            parts.append(f"--binary-dir=../{self.binary_dir}/$(uname -m)")
        if pytest_opts:
            parts.append(pytest_opts)
        cmds.append(" ".join(parts))

# --------------------------------------------------------------------
# KAYNAK: github.com/firecracker-microvm/firecracker (puan 448.0)
def group_snapshot_restore(test_step):
    """
    Generate a group step with specified parameters for each instance
    and kernel combination and handle "wait" command between steps
    https://buildkite.com/docs/pipelines/group-step
    """
    groups = []

    groups.append(
        {
            "key": "snapshot",
            **group(
                label=test_step["snapshot"][BkStep.LABEL],
                command=test_step["snapshot"][BkStep.COMMAND],
                instances=test_step["instances"],
                platforms=DEFAULT_PLATFORMS,
                timeout=test_step["snapshot"][BkStep.TIMEOUT],
                artifacts=test_step["snapshot"][BkStep.ARTIFACTS],
            ),
        }
    )
    snapshot_restore_combinations = []
    for dp in DEFAULT_PLATFORMS:
        for src_instance in test_step["instances"]:
            for dst_instance in [src_instance] + test_st

# --------------------------------------------------------------------
# KAYNAK: github.com/firecracker-microvm/firecracker (puan 448.0)
def pack_snapshots(test_name, tarball):
    """Commands that tar the snapshots a test left in its results directory."""
    return [
        # punch holes in mem snapshot tiles and tar them so they are preserved in S3
        f"find test_results/{test_name} -type f -name mem |xargs -P4 -t -n1 fallocate -d",
        f"mv -v test_results/{test_name} snapshot_artifacts",
        "mkdir -pv snapshots",
        f"tar cSvf {tarball} snapshot_artifacts",
    ]


def restore_step(
    pipeline, per_instance, tarball, *, label, agents, depends_on, extra_pytest_opts=""
):
    """Step that restores the snapshots in a tarball with the restore test."""
    return {
        "command": [
            f"buildkite-agent artifact download {tarball} .",
            f"tar xSvf {tarball}",
            *pipeline.devtool_test(
                pytest_opts=f"-m nonci -n8 --dist worksteal {extra_pytest_opts} integ

# --------------------------------------------------------------------
# KAYNAK: github.com/firecracker-microvm/firecracker (puan 448.0)
def snapshot_roundtrip_steps(
    pipeline, per_instance, instances, source_platforms, create_step_key
):
    """Steps that take snapshots to the next newer host kernel and back.

    `source_platforms` are the platforms that create snapshots for `instances`.
    The middle step restores one on the newer kernel, runs the guest and
    re-snapshots it twice. The new snapshot keeps the source kernel's vCPU
    register set.
    The final step restores that snapshot on the source kernel and runs the
    full checks.
    """
    resnapshot_test = "test_snap_resnapshot_from_artifacts"
    # A round-trip job with no snapshots must fail rather than report a skipped test.
    require_artifacts = "-o empty_parameter_set_mark=fail_at_collect"
    # DEFAULT_PLATFORMS lists kernels oldest first. Like the one-way restores,
    # only cross between adjacent versions.
    hops = [
        (source, midd

# --------------------------------------------------------------------
# KAYNAK: github.com/mrexodia/dumpulator (puan 442.5)
def debug(self):
        return ["dr0", "dr1", "dr2", "dr6", "dr7"]

    @property
    def fpu(self):
        if self._x64:
            return [f"ymm{i}" for i in range(16)]
        else:
            return [f"ymm{i}" for i in range(8)]

    def save(self, regs: Optional[Iterable[str]] = None):
        if regs is None:
            if self._x64:
                regs = self.gp + ["rip", "rflags"]
            else:
                regs = self.gp + ["eip", "eflags"]
        return { reg: self[reg] for reg in regs}

    def load(self, regs: Dict[str, int]):
        for reg, value in regs.items():
            self[reg] = value


class Arguments:
    def __init__(self, uc: Uc, memory: PageManager, regs: Registers, x64):
        self._uc = uc
        self._memory = memory
        self._regs = regs
        self._x64 = x64

    def __getitem__(self, index):

# --------------------------------------------------------------------
# KAYNAK: github.com/mrexodia/dumpulator (puan 442.5)
def debug(self, message: str):
        if self._debug:
            print(message)

    def info(self, message: str):
        if not self._quiet:
            print(message)

    @staticmethod
    def error(message: str):
        print(message)

    def _switch_segment(self, segment: SegmentRegisters, gs_base: Optional[int] = None, fs_base: Optional[int] = None):
        self.regs.cs = segment.cs
        self.regs.ss = segment.ss
        self.regs.ds = segment.ds
        self.regs.es = segment.es
        self.regs.fs = segment.fs
        self.regs.gs = segment.gs

        if gs_base is not None:
            self.regs.gs_base = gs_base
        if fs_base is not None:
            self.regs.fs_base = fs_base

    def _setup_gdt(self):
        # TODO: is the TSS actually necessary?
        self._pages.commit(TSS_BASE, PAGE_SIZE, MemoryProtect.PAGE_READWRITE)

# --------------------------------------------------------------------
# KAYNAK: github.com/mrexodia/dumpulator (puan 442.5)
def _setup_registry(self):
        self.handles.create_key(r"\Registry\Machine\System\CurrentControlSet\Control\Nls\Sorting\Versions", {
            "": "00060305",
            "000601xx": "SortWindows61.dll",
            "000602xx": "SortWindows62.dll",
            "000603xx": "kernel32.dll",
            "FF0000xx": "SortServer2003Compat.dll",
            "FF0406xx": "SortWindows6Compat.dll",
            "FF0502xx": "SortWindows6Compat.dll",
            "000604xx": "SortWindows64.dll",
        })

    def _setup_handles(self):
        import dumpulator.ntdevices as ntdevices
        self.console = ntdevices.ConsoleDeviceObject(R"\Device\ConDrv")
        self.stdin = ConsoleFileObject(ConsoleType.In)
        self.stdout = ConsoleFileObject(ConsoleType.Out)
        self.stderr = ConsoleFileObject(ConsoleType.Err)

        if self.console_handle != 0:
            se

# --------------------------------------------------------------------
# KAYNAK: github.com/mrexodia/dumpulator (puan 442.5)
def _setup_emulator(self, thread):
        self._setup_pebteb(thread)
        # TODO: map these using self.memory instead
        # map in codecaves (TODO: can be mapped as UC_PROT_NONE unless used)
        self._pages.commit(USER_CAVE, PAGE_SIZE, MemoryProtect.PAGE_EXECUTE_WRITECOPY)
        self._pages.write(USER_CAVE, b"\xCC" * PAGE_SIZE)
        self._pages.commit(KERNEL_CAVE, PAGE_SIZE, MemoryProtect.PAGE_EXECUTE_WRITECOPY)
        kernel_code = bytearray(b"\xCC" * (PAGE_SIZE // 2) + b"\x00" * (PAGE_SIZE // 2))
        kernel_code[IRETQ_OFFSET] = 0x48
        kernel_code[IRETD_OFFSET] = 0xCF
        self._pages.write(KERNEL_CAVE, bytes(kernel_code))

        # Set up context
        self._setup_gdt()
        if self._x64:
            self.regs.cs = windows_user_segment.cs
            self.regs.ss = windows_user_segment.ss
            self.regs.ds = windows_user_

# --------------------------------------------------------------------
# KAYNAK: github.com/mrexodia/dumpulator (puan 442.5)
def set_exception_hook(self, exception_hook: Optional[Callable[[ExceptionInfo], Optional[int]]]):
        previous_hook = self._exception_hook
        self._exception_hook = exception_hook
        return previous_hook

    def handle_exception(self):
        assert not self._exception._handling
        self._exception._handling = True

        if self._exception_hook is not None:
            hook_result = self._exception_hook(self._exception)
            if self.stopped:
                return None
            if hook_result is not None:
                # Clear the pending exception
                self._last_exception = self._exception
                self._exception = UnicornExceptionInfo()
                return hook_result

        if self._exception.type == ExceptionType.ContextSwitch:
            self.info(f"context switch, cip: {hex(self.regs.cip)}")

# --------------------------------------------------------------------
# KAYNAK: github.com/mrexodia/dumpulator (puan 442.5)
def NtCurrentProcess(self):
        return 0xFFFFFFFFFFFFFFFF if self._x64 else 0xFFFFFFFF

    def NtCurrentThread(self):
        return 0xFFFFFFFFFFFFFFFE if self._x64 else 0xFFFFFFFE

    def map_module(self, file_data: bytes, file_path: str = "", requested_base: int = 0, resolve_imports=True):
        if not file_path:
            file_path = "<unnamed>"
        print(f"Mapping module {file_path}")
        pe = PE(name=None, data=bytearray(file_data))
        image_size = pe.OPTIONAL_HEADER.SizeOfImage
        section_alignment = pe.OPTIONAL_HEADER.SectionAlignment
        assert section_alignment == 0x1000, f"Unsupported section alignment {hex(section_alignment)}"
        bits = 64 if pe.PE_TYPE == OPTIONAL_HEADER_MAGIC_PE_PLUS else 32
        assert bits == 8 * self.ptr_size(), f"PE architecture mismatch"

        if requested_base == 0:
            image_base

# --------------------------------------------------------------------
# KAYNAK: github.com/sapdragon/vac (puan 427.0)
def run_dispatch(name: str, dll: str, folder: str, work: Path) -> dict:
    research = RESEARCH / folder
    original, packet = research / "module.dll", research / "inputVacPacket_ScanId_4.bin"
    pairs = {"rebuild": BUILD / f"{dll}.dll", "noise": original}
    outputs: dict[str, str] = {}
    for label, other in pairs.items():
        dump = work / f"{name}_{label}"
        dump.mkdir(exist_ok=True)
        env = dict(os.environ, VAC_DISPATCH_DUMP=str(dump))
        proc = subprocess.run([str(TESTS / "dispatch_parity.exe"), str(original), str(other), str(packet)],
                              capture_output=True, text=True, env=env, timeout=300, errors="replace")
        outputs[label] = proc.stdout

    key = session_ice_key()
    limit = DISPATCH_REPORT_LIMIT.get(name, REPORT_SIZE)
    known = {i for start, end, _ in DISPATCH_KNOWN.get(name, []) for i in range(start, end + 1)}
    r

# --------------------------------------------------------------------
# KAYNAK: github.com/sapdragon/vac (puan 427.0)
def scan_nodes(self, module_id: int | None = None, version: int | None = None) -> list[ModuleNode]:
        nodes: list[ModuleNode] = []
        if self.bits != 32:
            return nodes
        for off in range(0, len(self.data) - 0x38, 4):
            try:
                pnext = read_u32(self.data, off)
                cur_id = read_u32(self.data, off + 4)
                cur_ver = read_u32(self.data, off + 8)
                fn = read_u32(self.data, off + 12)
            except struct.error:
                continue

            if module_id is not None and cur_id != module_id:
                continue
            if version is not None and cur_ver != version:
                continue
            if cur_id == 0 or cur_ver == 0:
                continue
            if cur_ver > 0x10000:
                continue

            worker_rva = self.va_or_rva_to_rva(fn)
            if

# --------------------------------------------------------------------
# KAYNAK: github.com/sapdragon/vac (puan 427.0)
def parse_patch_u32(text: str) -> tuple[int, int]:
    if "=" not in text:
        raise argparse.ArgumentTypeError("expected OFFSET=VALUE")
    left, right = text.split("=", 1)
    return parse_int(left), parse_int(right)


def apply_patch_u32(payload: bytearray, off: int, value: int) -> None:
    if off < 0 or off + 4 > len(payload):
        raise ValueError(f"patch offset 0x{off:x} is outside payload size 0x{len(payload):x}")
    payload[off:off + 4] = struct.pack("<I", value & 0xFFFFFFFF)


def hexdump(data: bytes, count: int, prefix: str = "") -> str:
    lines = []
    count = min(count, len(data))
    for off in range(0, count, 16):
        chunk = data[off:off + 16]
        lines.append(f"{prefix}{off:04x}  " + " ".join(f"{b:02x}" for b in chunk))
    return "\n".join(lines)


def diff_ranges(a: bytes, b: bytes, limit: int) -> tuple[int, int | None, list[tuple[int, int, int]]]:

# --------------------------------------------------------------------
# KAYNAK: github.com/sapdragon/vac (puan 427.0)
def apply_patch_u32(payload: bytearray, off: int, value: int) -> None:
    if off < 0 or off + 4 > len(payload):
        raise ValueError(f"patch offset 0x{off:x} is outside payload size 0x{len(payload):x}")
    payload[off:off + 4] = struct.pack("<I", value & 0xFFFFFFFF)


def hexdump(data: bytes, count: int, prefix: str = "") -> str:
    lines = []
    count = min(count, len(data))
    for off in range(0, count, 16):
        chunk = data[off:off + 16]
        lines.append(f"{prefix}{off:04x}  " + " ".join(f"{b:02x}" for b in chunk))
    return "\n".join(lines)


def diff_ranges(a: bytes, b: bytes, limit: int) -> tuple[int, int | None, list[tuple[int, int, int]]]:
    n = min(limit, len(a), len(b))
    count = 0
    first: int | None = None
    ranges: list[tuple[int, int, int]] = []
    start: int | None = None
    end = -1
    for i in range(n):
        if a[i] != b[i]:
            co

# --------------------------------------------------------------------
# KAYNAK: github.com/sapdragon/vac (puan 427.0)
def external_patches(pid: int, address: int = 0, size: int = 0) -> list[tuple[int, int]]:
    lo, hi = split_u64(address)
    return [
        (OFF_PID, pid),
        (OFF_TARGET_LO, lo),
        (OFF_TARGET_HI, hi),
        (OFF_TARGET_SIZE, size),
    ]


def local_file_patches(file_id: int, volume_serial: int) -> list[tuple[int, int]]:
    lo, hi = split_u64(file_id)
    return [
        (OFF_FLAGS, 0),
        (OFF_PID, 0),
        (OFF_TARGET_LO, lo),
        (OFF_TARGET_HI, hi),
        (OFF_TARGET_SIZE, volume_serial),
    ]


def spawn_hidden(argv: list[str]) -> subprocess.Popen:
    startupinfo = subprocess.STARTUPINFO()
    startupinfo.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startupinfo.wShowWindow = 0
    return subprocess.Popen(argv, startupinfo=startupinfo)


def file_id_and_volume(path: Path) -> tuple[int, int]:
    kernel32 = ctypes.WinDLL("kernel32", use_last_error

# --------------------------------------------------------------------
# KAYNAK: github.com/sapdragon/vac (puan 427.0)
def local_file_patches(file_id: int, volume_serial: int) -> list[tuple[int, int]]:
    lo, hi = split_u64(file_id)
    return [
        (OFF_FLAGS, 0),
        (OFF_PID, 0),
        (OFF_TARGET_LO, lo),
        (OFF_TARGET_HI, hi),
        (OFF_TARGET_SIZE, volume_serial),
    ]


def spawn_hidden(argv: list[str]) -> subprocess.Popen:
    startupinfo = subprocess.STARTUPINFO()
    startupinfo.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startupinfo.wShowWindow = 0
    return subprocess.Popen(argv, startupinfo=startupinfo)


def file_id_and_volume(path: Path) -> tuple[int, int]:
    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    CreateFileW = kernel32.CreateFileW
    CreateFileW.argtypes = [
        ctypes.c_wchar_p,
        ctypes.c_uint32,
        ctypes.c_uint32,
        ctypes.c_void_p,
        ctypes.c_uint32,
        ctypes.c_uint32,
        ctypes.c_void_p,
    ]

# --------------------------------------------------------------------
# KAYNAK: github.com/spender-sandbox/community-modified (puan 427.0)
def check_file_times(self, other):
        if ((self.createtime != 0 and self.createtime == other.createtime) or
            (self.lastwritetime != 0 and self.lastwritetime == other.lastwritetime) or
            (self.changetime != 0 and self.changetime == other.changetime)):
                file = other.filename.lower()
                if re.match(r'^[A-Z]?:\\Windows\\.*', file, re.IGNORECASE) or "\\system32\\" in file or "\\syswow64\\" in file:
                        return other.filename
        return None

class MimicsFiletime(Signature):
    name = "mimics_filetime"
    description = "Mimics the file times of a Windows system file"
    severity = 3
    categories = ["generic"]
    authors = ["Optiv"]
    minimum = "1.0"
    evented = True

    BasicFileInformation = 4

    def __init__(self, *args, **kwargs):
        Signature.__init__(self, *args, **kwargs)
        self.lastp

