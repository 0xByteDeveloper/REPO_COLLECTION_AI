# ALGORİTMA KATALOĞU (VM_DETECT_LAB) — 1.7K repo, 141.0M satır canlı analizden üretildi

> HARDCORE_EAT (gh_hardcore.py, MOD-14) çıktısı · kaynak: virtualmachine_detect.md koleksiyonu · tema: VM tespit/engelleme/bypass (CPUID, WMI/SMBIOS, MAC, artefakt, anti-debug, hook)


## 1. Yöntem dağılımı (hangi teknik kaç repoda görüldü)

| teknik | vuruş | repo | repo % |
|---|---|---|---|
| vm_strings | 242.2K | 782 | 47.3% |
| hook_bypass | 17.0K | 695 | 42.0% |
| binary_ops | 15.2K | 510 | 30.8% |
| disk_bios | 53.1K | 477 | 28.8% |
| proc_window | 4.0K | 356 | 21.5% |
| hwid_fp | 12.9K | 350 | 21.2% |
| cpuid_vendor | 25.3K | 331 | 20.0% |
| file_artifact | 9.5K | 263 | 15.9% |
| mac_oui | 4.0K | 255 | 15.4% |
| smbios_wmi | 6.4K | 251 | 15.2% |
| timing_att | 2.7K | 224 | 13.5% |
| anti_debug | 6.2K | 197 | 11.9% |
| registry_probe | 2.2K | 197 | 11.9% |
| brand_strings | 5.0K | 183 | 11.1% |
| vmx_patch | 10.2K | 174 | 10.5% |
| vmcall_port | 16.6K | 168 | 10.2% |
| rdtsc_probe | 2.3K | 141 | 8.5% |
| sidt_sgdt | 4.3K | 139 | 8.4% |
| io_backdoor | 911 | 53 | 3.2% |
| hyperv_leaf | 160 | 49 | 3.0% |
| gui_tool | 41.5K | 48 | 2.9% |

## 2. Bağımlılık sıralaması (kütüphane ekosistemi)

`@types/node`, `@types/react`, `@types/react-dom`, `typescript`, `ast`, `fcntl`, `authors`, `errno`, `@vitejs/plugin-react`, `dev`, `requests`, `react`, `eslint`, `react-dom`, `dotenv`, `pil`, `@eslint/js`, `ipaddress`, `shlex`, `fastapi`, `@playwright/test`, `cryptography`, `difflib`, `click`, `numpy`


## 3. En yüksek puanlı 25 repo (kendi projemize katacak kaynaklar)

| # | repo | puan | satır | teknikler |
|---|---|---|---|---|
| 1 | km851/amd-svm-hv | 792.5 | 14.3K | cpuid_vendor,vmcall_port,smbios_wmi,hook_bypass,sidt_sgdt |
| 2 | hyperdbg/hyperdbg | 790.5 | 188.0K | vmcall_port,mac_oui,binary_ops,vmx_patch,cpuid_vendor |
| 3 | cutecatsandvirtualmachines/sklib | 747.0 | 68.7K | cpuid_vendor,vmcall_port,hook_bypass,vmx_patch,disk_bios |
| 4 | nodirumurkulov/sandbox-artifact-detector | 718.5 | 7.1K | vm_strings,cpuid_vendor,file_artifact,io_backdoor,rdtsc_probe |
| 5 | ayoubfaouzi/al-khaser | 707.5 | 12.7K | vm_strings,smbios_wmi,anti_debug,file_artifact,cpuid_vendor |
| 6 | at0m-b0mb/vmware-hidden-mode | 686.0 | 3.0K | vm_strings,vmx_patch,cpuid_vendor,smbios_wmi,disk_bios |
| 7 | xhscfq/unrealvtdbg | 631.0 | 368.1K | cpuid_vendor,hook_bypass,smbios_wmi,vmcall_port,anti_debug |
| 8 | weltling/virtio-villain | 607.5 | 146.1K | disk_bios,vm_strings,cpuid_vendor,file_artifact,binary_ops |
| 9 | notrequiem/vmaware | 596.0 | 20.0K | vm_strings,cpuid_vendor,sidt_sgdt,smbios_wmi,hook_bypass |
| 10 | wesmar/wsa-next | 582.5 | 80.2K | binary_ops,file_artifact,hwid_fp,hook_bypass,timing_att |
| 11 | not1cyyy/powervm | 582.0 | 96.2K | anti_debug,hook_bypass,binary_ops,cpuid_vendor,mac_oui |
| 12 | solo5/solo5 | 576.5 | 53.1K | vm_strings,disk_bios,vmcall_port,cpuid_vendor,sidt_sgdt |
| 13 | hoshimin/kernel-bridge | 567.5 | 23.0K | vmcall_port,binary_ops,cpuid_vendor,mac_oui,vmx_patch |
| 14 | xen-project/xen | 562.0 | 851.1K | vm_strings,smbios_wmi,cpuid_vendor,file_artifact,brand_strings |
| 15 | troposteff/winqemu | 555.0 | 54.8K | vm_strings,disk_bios,file_artifact,mac_oui,proc_window |
| 16 | ohtox/pafishx | 552.5 | 1.9K | vm_strings,cpuid_vendor,file_artifact,rdtsc_probe,disk_bios |
| 17 | donnaskiez/ac | 551.0 | 50.0K | cpuid_vendor,vmcall_port,sidt_sgdt,smbios_wmi,binary_ops |
| 18 | gbps/gbhv | 546.5 | 36.0K | vmcall_port,cpuid_vendor,mac_oui,sidt_sgdt,vmx_patch |
| 19 | lauw70/node-vm-detection | 544.0 | 1.9K | vm_strings,smbios_wmi,rdtsc_probe,cpuid_vendor,registry_probe |
| 20 | a0rtega/pafish | 543.0 | 2.5K | vm_strings,smbios_wmi,cpuid_vendor,brand_strings,registry_probe |
| 21 | huai-tian/gepthooks | 543.0 | 11.3K | vmcall_port,vmx_patch,binary_ops,rdtsc_probe,sidt_sgdt |
| 22 | nguyenchicong035/cawere | 538.0 | 9.4K | vm_strings,brand_strings,smbios_wmi,hook_bypass,disk_bios |
| 23 | wbenny/hvpp | 532.5 | 45.0K | hook_bypass,vmcall_port,vmx_patch,vm_strings,cpuid_vendor |
| 24 | siemens/jailhouse | 518.5 | 64.3K | vm_strings,vmcall_port,cpuid_vendor,vmx_patch,sidt_sgdt |
| 25 | virtio-win/kvm-guest-drivers-windows | 514.5 | 136.8K | disk_bios,vm_strings,binary_ops,mac_oui,smbios_wmi |

## 4. Hasat edilmiş algoritma parçaları (en iyi gerçek kodlar)


### CPUID_IO

**`restore_vmx`** — at0m-b0mb/vmware-hidden-mode (puan 686.0):

```py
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
    vmx_path.write_text(backup.rea
```

**`patch_vmx`** — at0m-b0mb/vmware-hidden-mode (puan 686.0):

```py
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

    original = vmx_path.read_text(encoding="u
```

**`scan_vmx`** — at0m-b0mb/vmware-hidden-mode (puan 686.0):

```py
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
   
```

**`cloud_hypervisor_firmware`** — weltling/virtio-villain (puan 607.5):

```py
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
            CLOUD_HYPERVISOR_REPOSITORY, CLOUD_HYP
```


### WMI_SMBIOS

**`resolve_firmware`** — weltling/virtio-villain (puan 607.5):

```py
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
        cache, kernel, initramfs, firmware, SHARED_CM
```

**`smbios_selection_option`** — weltling/virtio-villain (puan 607.5):

```py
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
 
```

**`smbios_identity`** — weltling/virtio-villain (puan 607.5):

```py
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
        raise 
```

**`openvmm_firmware`** — weltling/virtio-villain (puan 607.5):

```py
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
            artifacts.download(OPE
```


### TIMING_IDT

**`rdtsc`** — hoshimin/kernel-bridge (puan 567.5):

```py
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
            return sel
```

**`rdtscp`** — hoshimin/kernel-bridge (puan 567.5):

```py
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
            status = self
```

**`check_timing`** — seymore-bawts/anti-debug-techniques (puan 327.5):

```py
def check_timing() -> Dict[str, Any]:
    """Measure timing for a simple operation."""
    start = time.perf_counter_ns()
    # Simple, fast operation
    _ = [i for i in range(1000)]
    end = time.perf_counter_ns()
    
    # Threshold in nanoseconds - arbitrary but heuristic
    threshold = 100000 
    duration = end - start
    if duration > threshold:
        return {'detected': True, 'details': f'Execution too slow: {duration}ns', 'confidence': 0.6}
    return {'detected': False, 'details': f'Execution normal: {duration}ns', 'confidence': 0.6}

def check_env_vars() -> Dict[str, Any]:
    """Check for debugger-related environment variables."""
    # Common vars set by debuggers
    env_
```

**`test_serial_chunk_budget_covers_full_guest_path_and_counter_width`** — mizzen-studios/qnx-hostshare (puan 236.5):

```py
 def test_serial_chunk_budget_covers_full_guest_path_and_counter_width(self):
  payload=bytes(range(256))*1024
  path='/data/hs-'+'a'*32+'/'+('x'*24)
  logs=[]
  def exchange(wire,marker,timeout):
   self.assertLessEqual(len(wire),LINE_BYTES)
   self.assertEqual(wire.count(b'\n'),1)
   return marker+b'\n'
  result=transfer(payload,path,exchange,logs.append,readback=lambda *_:payload)
  self.assertLess(result['chunk_bytes'],192)
  self.assertEqual(result['max_command_bytes'],LINE_BYTES)
  self.assertEqual([e['offset'] for e in logs if e['event']=='ack'][-1],len(payload))
 def test_rejected_probe_aborts_before_init(self):
  with self.assertRaises(ValueError):self.trial(b'known bytes',fault='tr
```


### ARTIFACT_MAC

**`is_vmware_mac`** — at0m-b0mb/vmware-hidden-mode (puan 686.0):

```py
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
            print(f"\n  [!] VM appears
```

**`process`** — xhscfq/unrealvtdbg (puan 631.0):

```py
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

    def process_bitfield(self, doc:
```

**`process_group`** — xhscfq/unrealvtdbg (puan 631.0):

```py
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
        text = text.repl
```

**`process_definition`** — xhscfq/unrealvtdbg (puan 631.0):

```py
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
        text =
```


### BYPASS_HOOK

**`scan_hooks`** — wesmar/wsa-next (puan 582.5):

```py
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
                  
```

**`patch`** — wesmar/wsa-next (puan 582.5):

```py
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
   
```

**`patch_linker`** — wesmar/wsa-next (puan 582.5):

```py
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
    pho
```

**`patch_va_list_and_gencode`** — wesmar/wsa-next (puan 582.5):

```py
def patch_va_list_and_gencode(data):
    expect(data, CONVERT_LEN_GT0, bytes.fromhex("4181e6ffffff7f"), "ConvertVAList len > 0")
    expect(data, CONVERT_RESUME, bytes.fromhex("488b4320"), "ConvertVAList resume")
    expect(data, CTOR, bytes.fromhex("554889e58b4e18"), "GuestVAListParams constructor")
    expect(data, 0x351824, bytes.fromhex("e887b51000"), "end of the constructor's assert")

    # The constructor: mark "not read yet" (gr_offs = -1) and keep the guest's va_list pointer.
    stub = bytes.fromhex("c707ffffffff" "48897710" "c3")  # movl $-1,(%rdi); movq %rsi,0x10(%rdi); ret
    data[CTOR:VA_CAVE] = stub + b"\xcc" * (VA_CAVE - CTOR - len(stub))
    data[CONVERT_LEN_GT0:CONVERT_RES
```


### ANTI_DEBUG

**`DebuggerModuleTestingBRAM_test`** — hyperdbg/hyperdbg (puan 790.5):

```py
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
    assert Lo
```

**`DebuggerPacketReceiver_test`** — hyperdbg/hyperdbg (puan 790.5):

```py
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

    clock = Clock(du
```

**`DebuggerPacketSender_test`** — hyperdbg/hyperdbg (puan 790.5):

```py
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
    # Start 
```

**`receive_debugcon`** — zero-tang/noirvisor (puan 456.0):

```py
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
			debugcon=b"".
```


### DIGER

**`scan_for_pattern`** — km851/amd-svm-hv (puan 792.5):

```py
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
print("FindKernel
```

**`is_vm_running`** — at0m-b0mb/vmware-hidden-mode (puan 686.0):

```py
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
            sys.exit
```

**`write_guest_script`** — at0m-b0mb/vmware-hidden-mode (puan 686.0):

```py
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


# ════════════════════════
```

**`checks`** — weltling/virtio-villain (puan 607.5):

```py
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
        "
```
