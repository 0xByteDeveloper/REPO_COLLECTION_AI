"""isowx.core.collectors — sistem görünümü arka uçları.

SystemView soyutlaması sayesinde aynı denetçiler (audit/*) üç ortamda çalışır:
  1. MockSystemView      — demo/test (vanilla veya editli profiller)
  2. PowerShellJsonView  — IWX-LiveAudit.ps1 çıktısı (canlı Windows)
  3. HiveView            — offline imaj (regipy ile yüklü kovanlar) [opsiyonel]
"""
import json
from abc import ABC, abstractmethod
from pathlib import Path

from .. import data


class SystemView(ABC):
    """Denetçilerin ihtiyaç duyduğu salt-okunur sistem görünümü."""

    @abstractmethod
    def os_info(self) -> dict: ...

    @abstractmethod
    def service(self, name: str):
        """{'start': 2|3|4, 'display': str} ya da hizmet yoksa None."""

    @abstractmethod
    def task_exists(self, path: str) -> bool: ...

    @abstractmethod
    def reg_get(self, hive: str, path: str, name: str):
        """Değer yoksa None."""

    def reg_key_exists(self, hive: str, path: str) -> bool:
        """Anahtar varlığı (HiveView gerçek, diğerleri sınırlı)."""
        return False

    @abstractmethod
    def appx_installed(self, name: str) -> bool: ...

    @abstractmethod
    def appx_list(self) -> list: ...

    @abstractmethod
    def hosts_domains(self) -> set: ...

    @abstractmethod
    def firewall_rule_exists(self, name: str) -> bool: ...

    @abstractmethod
    def file_exists(self, win_path: str) -> bool: ...

    @abstractmethod
    def product_name(self) -> str: ...


# ---------------------------------------------------------------------------
# Mock: vanilla Windows 11 (her telemetri AÇIK) ve "editli" (Atlas benzeri)
# ---------------------------------------------------------------------------

# Gerçek editli Windows'ların (Atlas/Revi/Tiny) DOKUNMADIĞI satıcı politikaları:
# bu yollar 'editli' mock'ta uygulanmaz — tam olarak bizim doldurduğumuz boşluk.
_VENDOR_PATH_MARKERS = (
    r"policies\microsoft\edge", r"policies\google",
    r"policies\microsoft\office", r"policies\microsoft\visualstudio",
    r"vscommon", r"office\16.0\osm",
)


def _is_vendor_policy(e) -> bool:
    p = e["path"].lower()
    return any(m in p for m in _VENDOR_PATH_MARKERS)


# Windows'taki tipik varsayılan başlangıç türleri (2=otomatik 3=elle 4=kapalı)
_DEFAULT_START = {
    "DiagTrack": 2, "dmwappushservice": 3, "WerSvc": 3, "MapsBroker": 3,
    "RemoteRegistry": 3, "RetailDemo": 3, "Fax": 3, "WMPNetworkSvc": 3,
    "SEMgrSvc": 3, "WalletService": 3, "WpcMonSvc": 3, "SharedAccess": 3,
    "lfsvc": 3, "PhoneSvc": 3, "DPS": 2, "WdiServiceHost": 3, "WdiSystemHost": 3,
    "XblAuthManager": 3, "XboxGipSvc": 3, "XboxNetApiSvc": 3, "XblGameSave": 3,
    "GamingServices": 3, "SysMain": 2, "WSearch": 2, "WbioSrvc": 3,
    "Spooler": 2, "SCardSvr": 3, "TrkWks": 2,
    "WaaSMedicSvc": 3, "wuauserv": 3, "UsoSvc": 3, "DoSvc": 2, "NvTelemetry": 3,
}

# Birkaç önemli anahtarın GERÇEK varsayılan değeri (yok sayılmaz, birebir yazılır)
_REG_DEFAULTS = {
    ("HKCU", r"Software\Microsoft\Windows\CurrentVersion\AdvertisingInfo", "Enabled"): 1,
    ("HKCU", r"System\GameConfigStore", "GameDVR_Enabled"): 1,
    ("HKLM", r"SYSTEM\CurrentControlSet\Control\Session Manager\Power", "HiberbootEnabled"): 1,
    ("HKLM", r"SOFTWARE\Policies\Microsoft\Windows\DataCollection", "AllowTelemetry"): 1,
}


class MockSystemView(SystemView):
    """Demo/test görünümü. edited=True → 'Atlas benzeri' editli imaj simülasyonu:
    safe tier kapanmış; aggressive/extreme/thirdparty/update + ağ katmanı AÇIK kalmış
    (gerçek editli Windows'ların ortak eksiğinin ta kendisi)."""

    def __init__(self, edited: bool = False, distro: str = "AtlasOS", label: str = None):
        self.edited = edited
        self.distro = distro if edited else None
        self._label = label or ("editli imaj (%s benzeri)" % distro if edited
                                else "vanilla Windows 11 Pro 23H2")
        self._svc = {}
        self._tasks = set()
        self._reg = {}
        self._appx = set(a["name"] for a in data.appx())
        self._appx |= set(data._load("appx")["protected"])
        # fabrika çıkışı kurulu gelen ama sökme listemizde olmayan paketler
        # (parmak izi 'appx_absent' sinyallerinin düzgün çalışması için)
        if not edited:
            self._appx |= {"Microsoft.MicrosoftEdge", "Microsoft.OneDriveSync"}
        self._hosts = set()
        self._fw = set()
        self._files = set()
        self._build()

    def _build(self):
        safe = {"safe"}
        for e in data.services():
            svc = {"start": _DEFAULT_START.get(e["name"], 3),
                   "display": e["display"]}
            if self.edited and e["tier"] in safe:
                svc["start"] = 4  # editli imajlar safe-tier servisleri kapatır
            self._svc[e["name"]] = svc
        for e in data.tasks():
            if not (self.edited and e["tier"] in safe):
                self._tasks.add(e["path"])
        for e in data.registry():
            apply_it = self.edited and e["tier"] in safe and not _is_vendor_policy(e)
            if apply_it:
                self._reg[(e["hive"], e["path"], e["name"])] = e["value"]
            elif (e["hive"], e["path"], e["name"]) in _REG_DEFAULTS:
                self._reg[(e["hive"], e["path"], e["name"])] = _REG_DEFAULTS[
                    (e["hive"], e["path"], e["name"])]
        if self.edited:
            # editli imajlar safe-tier appx'leri söker
            for e in data.appx():
                if e["tier"] == "safe":
                    self._appx.discard(e["name"])
            if self.distro == "AtlasOS":
                self._files.add(r"Windows\AtlasModules")

    # --- görünüm metotları ---
    def os_info(self) -> dict:
        product = "Windows 11 Pro"
        if self.edited and self.distro == "AtlasOS":
            product = "Windows 11 Pro (AtlasOS)"
        elif self.edited and self.distro == "ReviOS":
            product = "Windows 11 Pro (ReviOS)"
        return {"product": product, "version": "23H2", "build": "22631",
                "edition": "Pro", "label": self._label}

    def service(self, name: str):
        return self._svc.get(name)

    def task_exists(self, path: str) -> bool:
        return path in self._tasks

    def reg_get(self, hive: str, path: str, name: str):
        return self._reg.get((hive, path, name))

    def appx_installed(self, name: str) -> bool:
        return name in self._appx

    def appx_list(self) -> list:
        return sorted(self._appx)

    def hosts_domains(self) -> set:
        return set(self._hosts)

    def firewall_rule_exists(self, name: str) -> bool:
        return name in self._fw

    def file_exists(self, win_path: str) -> bool:
        return win_path in self._files

    def product_name(self) -> str:
        return self.os_info()["product"]


# ---------------------------------------------------------------------------
# Canlı Windows: IWX-LiveAudit.ps1 JSON çıktısı
# ---------------------------------------------------------------------------

class PowerShellJsonView(SystemView):
    """tools/IWX-LiveAudit.ps1 çıktısını okuyan görünüm.

    Şema: {"os": {...}, "services": {ad: {"start": int, "display": str}},
           "tasks": [yol...], "registry": {"HKLM\\yol\\ad": deger},
           "appx": [ad...], "hosts": [alanadi...],
           "firewall_rules": [ad...], "files": [yol...]}"""

    def __init__(self, json_path):
        raw = json.loads(Path(json_path).read_text(encoding="utf-8-sig"))
        self._os = raw.get("os", {})
        self._services = raw.get("services", {})
        self._tasks = set(raw.get("tasks", []))
        self._registry = raw.get("registry", {})
        self._appx = set(raw.get("appx", []))
        self._hosts = set(d.lower() for d in raw.get("hosts", []))
        self._fw = set(raw.get("firewall_rules", []))
        self._files = set(raw.get("files", []))

    def os_info(self) -> dict:
        return self._os

    def service(self, name: str):
        return self._services.get(name)

    def task_exists(self, path: str) -> bool:
        return path in self._tasks

    def reg_get(self, hive: str, path: str, name: str):
        return self._registry.get(f"{hive}\\{path}\\{name}")

    def appx_installed(self, name: str) -> bool:
        return name in self._appx

    def appx_list(self) -> list:
        return sorted(self._appx)

    def hosts_domains(self) -> set:
        return self._hosts

    def firewall_rule_exists(self, name: str) -> bool:
        return name in self._fw

    def file_exists(self, win_path: str) -> bool:
        return win_path in self._files

    def product_name(self) -> str:
        return self._os.get("product", "?")


# ---------------------------------------------------------------------------
# Offline imaj: regipy ile kovan okuma (opsiyonel bağımlılık)
# ---------------------------------------------------------------------------

class HiveView(SystemView):
    """Uygulanmış (wimlib/DISM ile açılmış) imaj dizininden kovanları okur.

    image_dir: imaj kökü (içinde Windows/System32/config ve Users/Default/NTUSER.DAT)
    regipy yüklü değilse sınırlı çalışır ve uyarı verir."""

    def __init__(self, image_dir: str):
        import warnings
        try:
            from regipy.registry import RegistryHive  # noqa: F401
            self._regipy = True
        except ImportError:
            self._regipy = False
            warnings.warn("regipy yüklü değil: 'pip install regipy' "
                          "(offline kovan okuma için gerekli). Kovan tabanlı "
                          "denetimler atlanacak.")
        self._dir = Path(image_dir)
        self._hives = {}
        self._os = {}
        self._tasks = set()
        if self._regipy:
            self._load_hives()

    def _hive_path(self, hive_file: str):
        if hive_file == "NTUSER.DAT":
            return self._dir / "Users" / "Default" / "NTUSER.DAT"
        return self._dir / "Windows" / "System32" / "config" / hive_file

    def _load_hives(self):
        from regipy.registry import RegistryHive
        for hf in ("SOFTWARE", "SYSTEM", "NTUSER.DAT"):
            p = self._hive_path(hf)
            if p.exists():
                self._hives[hf] = RegistryHive(str(p), parse_reparse_points=False)
        sw = self._hives.get("SOFTWARE")
        if sw:
            try:
                key = sw.get_key(
                    r"Microsoft\Windows NT\CurrentVersion")
                vals = {v.name: v.value for v in key.iter_values()}
                self._os = {
                    "product": str(vals.get("ProductName", "?")),
                    "build": str(vals.get("CurrentBuildNumber", "?")),
                    "version": str(vals.get("DisplayVersion",
                                            vals.get("ReleaseId", "?"))),
                    "edition": str(vals.get("EditionID", "?")),
                    "label": str(self._dir),
                }
            except Exception as exc:  # kovan sürümü/bozukluk
                self._os = {"product": "?", "error": str(exc)}
        sysm = self._hives.get("SYSTEM")
        if sysm:
            try:
                ccs = sysm.get_key(
                    r"Select").get_value("Current")
                base = rf"ControlSet{ccs:03d}\Services"
                svcs = sysm.get_key(base)
                self._svc_base = base
                self._svcs = {s.name: s for s in svcs.iter_subkeys()}
            except Exception:
                self._svcs = {}
        else:
            self._svcs = {}

    # --- görünüm metotları ---
    def os_info(self) -> dict:
        return self._os

    def service(self, name: str):
        if not hasattr(self, "_svcs") or not self._svcs:
            return None
        # şablonlu servisler (CDPUserSvc_xxxxx) için ön ek eşleşmesi
        key = name
        if name not in self._svcs:
            for k in self._svcs:
                if k.lower().startswith(name.lower() + "_"):
                    key = k
                    break
        node = self._svcs.get(key)
        if node is None:
            return None
        try:
            start = node.get_value("Start")
        except Exception:
            start = None
        return {"start": start if isinstance(start, int) else 3, "display": key}

    def task_exists(self, path: str) -> bool:
        # offline: Schedule kovanı içindeki görev adlarıyla kaba eşleşme
        sysm = self._hives.get("SYSTEM")
        if not sysm:
            return False
        task_name = path.rsplit("\\", 1)[-1]
        try:
            ccs = sysm.get_key(r"Select").get_value("Current")
            base = rf"ControlSet{ccs:03d}\Services\Schedule\TaskCache\Tasks"
            for t in sysm.get_key(base).iter_subkeys():
                try:
                    if str(t.get_value("Path")) == "\\" + path.strip("\\"):
                        return True
                except Exception:
                    continue
        except Exception:
            pass
        return task_name in getattr(self, "_tasks_fallback", set())

    def reg_get(self, hive: str, path: str, name: str):
        if not self._regipy:
            return None
        hf = "NTUSER.DAT" if hive == "HKCU" else hive.split("\\")[0]
        # HKLM\SOFTWARE\... → SOFTWARE kovanı; HKLM\SYSTEM\... → SYSTEM kovanı
        if hive == "HKLM" and path.startswith("SOFTWARE"):
            hf, sub = "SOFTWARE", path
        elif hive == "HKLM" and path.startswith("SYSTEM"):
            hf, sub = "SYSTEM", path[len("SYSTEM\\"):] if path != "SYSTEM" else ""
        else:
            hf, sub = "NTUSER.DAT", path
        h = self._hives.get(hf)
        if not h:
            return None
        try:
            return h.get_key(sub).get_value(name)
        except Exception:
            return None

    def appx_installed(self, name: str) -> bool:
        return name in self.appx_list()

    def appx_list(self) -> list:
        # offline: provisioned appx'ler SOFTWARE\Microsoft\Windows\CurrentVersion\
        # Appx\AppxAllUserStore\StagedThemes altında değil; kaba yöntem:
        sw = self._hives.get("SOFTWARE")
        if not sw:
            return []
        names = getattr(self, "_appx_cache", None)
        if names is None:
            names = []
            try:
                base = (r"Microsoft\Windows\CurrentVersion\Appx"
                        r"\AppxAllUserStore\Staged")
                for k in sw.get_key(base).iter_subkeys():
                    names.append(k.name)
            except Exception:
                pass
            self._appx_cache = names
        return names

    def hosts_domains(self) -> set:
        p = self._dir / "Windows" / "System32" / "drivers" / "etc" / "hosts"
        out = set()
        if p.exists():
            for line in p.read_text(encoding="utf-8", errors="ignore").splitlines():
                parts = line.split()
                if len(parts) >= 2 and not parts[0].startswith("#"):
                    out.add(parts[1].lower())
        return out

    def firewall_rule_exists(self, name: str) -> bool:
        return False  # offline imajda WFP kuralı okuma yok

    def file_exists(self, win_path: str) -> bool:
        return (self._dir / win_path).exists()

    def product_name(self) -> str:
        return self._os.get("product", "?")
