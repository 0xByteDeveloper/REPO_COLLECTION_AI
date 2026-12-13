//generated_signatures.h — feed_dev.py üretimidir (ELLE DEĞİŞTİRME).
//Kaynak: data/parti1_findings.jsonl | repo: 14218
//D18 FP-hijyen v2: her-PC/host-tarafı anahtarlar, prose artıkları, kesik
//  anahtarlar ve gerçek-vendor OUI'leri (Cisco/Realtek/Supermicro) FİLTRELENDİ.
//  Registry girdileri HKLM-GÖRELİDİR (RegOpenKeyExA(HKLM,...) ile birebir).
//  MAC/disk/vendor tabloları vettli izin listesidir (kanonik sanallaştırıcı değerleri).
//Üretim: parti besleme protokolü (DEV/README.md) — her parti yenilenir.
#pragma once
// HKLM-göreli; her girdi >=2 ayri repoda dogrulandi
static const char* gParti1RegistryKeys[] = {
    "SOFTWARE\\VMware, Inc.\\VMware Tools",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxGuest",
    "SYSTEM\\ControlSet001\\Services\\VBoxGuest",
    "SYSTEM\\ControlSet001\\Services\\VBoxMouse",
    "SOFTWARE\\Oracle\\VirtualBox Guest Additions",
    "SYSTEM\\ControlSet001\\Services\\VBoxService",
    "SYSTEM\\ControlSet001\\Services\\VBoxSF",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxMouse",
    "HARDWARE\\Description\\System ",
    "SYSTEM\\CurrentControlSet\\Services\\vmmouse",
    "SYSTEM\\ControlSet001\\Services\\vmmouse",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxSF",
    "SYSTEM\\ControlSet001\\Services\\VirtIO-FS Service",
    "SYSTEM\\ControlSet001\\Services\\VirtioSerial",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxService",
    "CurrentControlSet\\Enum\\SCSI\\Disk",
    "SYSTEM\\CurrentControlSet\\Services\\VBoxVideo"
};

// misafir-tarafi artefaktlar (konak surucu/araclari elendi)
static const char* gParti1ArtifactFiles[] = {
    "vmtoolsd.exe",
    "VBoxMouse.sys",
    "vboxservice.exe",
    "VBoxGuest.sys",
    "vboxtray.exe",
    "VBoxSF.sys",
    "vmmouse.sys",
    "vmwaretray.exe",
    "vmwareuser.exe",
    "xenservice.exe",
    "VBoxVideo.sys",
    "prl_tools.exe",
    "vmhgfs.sys",
    "VMwareService.exe",
    "prl_cc.exe",
    "vmacthlp.exe",
    "vmsrvc.exe",
    "vmmousever.dll",
    "vboxmrxnp.dll",
    "vboxdisp.dll",
    "vmusrvc.exe",
    "VBoxHook.dll",
    "VBoxControl.exe",
    "vm3dservice.exe",
    "vboxogl.dll",
    "VBoxSF.dll",
    "VBoxDrvInst.exe",
    "vmhgfs.dll",
    "vmGuestLib.dll",
    "VBoxGuest.dll",
    "vboxoglpassthroughspu.dll",
    "xen.sys",
    "prl_fs.sys",
    "vm3dmp.sys",
    "vmscsi.sys",
    "vmmemctl.sys",
    "VMwareHostOpen.exe",
    "vmxnet.sys",
    "vmusbmouse.sys",
    "prl_tools_service.exe",
    "vboxadd.exe",
    "VMwareToolsUpgrader.exe",
    "vmx_svga.sys",
    "VBoxWindowsAdditions.exe",
    "vmx_fb.sys",
    "VBoxOGLrenderspu.dll",
    "vmxnet3.sys",
    "vboxoglcrutil.dll",
    "vboxoglfeedbackspu.dll",
    "VBoxDispD3D.dll",
    "vmwaretoolboxcmd.exe",
    "VMwareGuestLib.dll",
    "XenVss.dll",
    "VBoxClipboard.exe"
};

// misafir surecleri + vetli Linux comm'lar (vmtoolsd/vboxservice/...)
static const char* gParti1ProcessNames[] = {
    "vmtoolsd.exe",
    "vboxservice.exe",
    "vboxtray.exe",
    "vmwaretray.exe",
    "vmwareuser.exe",
    "qemu-ga.exe",
    "xenservice.exe",
    "prl_tools.exe",
    "prl_cc.exe",
    "vmtoolsd",
    "vboxservice",
    "vboxclient",
    "qemu-ga",
    "prl_tools_service"
};

// VETTLİ OUI izin listesi: QEMU/VMware x3/Hyper-V/VBox/Xen x2/Parallels
static const char* gParti1MacPrefixes[] = {
    "52:54:00",
    "00:50:56",
    "00:0C:29",
    "00:05:69",
    "00:15:5D",
    "08:00:27",
    "00:16:3E",
    "00:25:86",
    "00:1C:42"
};

// VETTLİ model listesi: gerçek /sys/block + WMI DiskDrive dizeleri
static const char* gParti1DiskModels[] = {
    "QEMU HARDDISK",
    "QEMU DVD-ROM",
    "QEMU QEMU HARDDISK",
    "VBOX HARDDISK",
    "VBOX CD-ROM",
    "VMware Virtual disk",
    "VMware Virtual IDE Hard Drive",
    "VMware Virtual SATA Hard Drive",
    "VMware Virtual NVMe Disk",
    "VMware Virtual Platform",
    "virtio disk",
    "virtio-blk disk",
    "virtio-scsi disk",
    "virtio block",
    "Virtual Machine"
};

// VETTLİ CPUID 0x40000000 imzaları (12 bayt)
static const char* gParti1VendorStrings[] = {
    "Microsoft Hv",
    "KVMKVMKVM",
    "VMwareVMware",
    "VBoxVBoxVBox",
    "XenVMMXenVMM",
    "TCGTCGTCGTCG",
    "prl hyperv"
};

// gerçek Win32_* sınıfları (izal izin listesi)
static const char* gParti1WmiClasses[] = {
    "Win32_ComputerSystem",
    "Win32_Processor",
    "Win32_BIOS",
    "Win32_DiskDrive",
    "Win32_BaseBoard",
    "Win32_ComputerSystemProduct",
    "Win32_NetworkAdapterConfiguration",
    "Win32_NetworkAdapter",
    "Win32_OperatingSystem",
    "Win32_PnPEntity",
    "Win32_CacheMemory",
    "Win32_Fan",
    "Win32_VideoController",
    "Win32_VoltageProbe",
    "Win32_Process",
    "Win32_NTEventlogFile",
    "Win32_PortConnector",
    "Win32_LogicalDisk",
    "Win32_SystemDriver",
    "Win32_Tpm",
    "Win32_Product",
    "Win32_SCSIController",
    "Win32_PhysicalMedia",
    "Win32_DesktopMonitor",
    "Win32_DeviceGuard",
    "Win32_ShadowCopy",
    "Win32_StartupCommand",
    "Win32_ProcessStartTrace",
    "Win32_TSGeneralSetting",
    "Win32_DeviceMemoryAddress",
    "Win32_TerminalServiceSetting",
    "Win32_PhysicalMemory",
    "Win32_Keyboard",
    "Win32_DeviceChangeEvent",
    "Win32_MotherboardDevice",
    "Win32_PnPSignedDriver",
    "Win32_Service"
};

static constexpr int gParti1Counts[7] = {17,54,14,9,15,7,37};
