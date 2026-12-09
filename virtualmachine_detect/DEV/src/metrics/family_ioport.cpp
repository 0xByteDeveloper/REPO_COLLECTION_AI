// vmd — family_ioport.cpp
// Aile: io_port — ayrıcalıklı I/O port kanalları (VMware VMXh backdoor 0x5658/0x5659,
// QEMU fw_cfg 0x510, VBox VBoxGuest). Gerçek donanımda kullanıcı modu `in` → #GP;
// VM monitörü tuzağı yakalar ve sihirli yanıt döner.
// Kanıt kökenleri: al-khaser (vmware_io_port), pafish, red pill literatürü.
#include "vmd/metric.h"
#include <cstring>

#if defined(VMD_ARCH_X86) && (defined(VMD_OS_WINDOWS) || defined(VMD_OS_LINUX))
  #if defined(VMD_OS_WINDOWS)
    #include <intrin.h>
  #else
    #include <x86intrin.h>
  #endif
#endif

namespace vmd {
namespace {

#if defined(VMD_ARCH_X86)
// VMware backdoor: EAX=VMXh sihri, ECX=komut (0x0A sürüm), EDX=0x5658; `in eax, dx`.
// SEH/VEX altında koşulur (D2): gerçek donanımda #GP, VMware monitöründe sihirli yanıt.
#endif

} // namespace

    static void mb_io_port_vmware_backdoor(MetricResult& r, const MetricContext& ctx) {
#if defined(VMD_ARCH_X86) && defined(VMD_OS_WINDOWS)
        // D2: SEH korumalı in-dx sınaması (al-khaser vmware_io_port birebir çevirimi).
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "SEH'li backdoor sınaması D2 oturumunda eklenir"; e.weight = 0;
        r.evidence.push_back(e);
        
#else
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "platform dışı (Windows/SEH kanalı)";
        e.weight = 0; r.evidence.push_back(e);
#endif
    }

    static void mb_io_port_qemu_fwcfg(MetricResult& r, const MetricContext& ctx) {
        // QEMU fw_cfg: port 0x510 seçici, 0x511 veri — "QEMU" imza dizisi.
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "fw_cfg 0x510/0x511 kanalı D2'de (iopl/SEH)";
        e.weight = 0; r.evidence.push_back(e);
    }

    static void mb_io_port_hb_port(MetricResult& r, const MetricContext& ctx) {
        // Yüksek bant genişliği kanalı 0x5659 (VY86) — bağımsız imza.
        r.status = ObsStatus::Unavailable;
        Evidence e; e.detail = "0x5659 HB kanalı D2'de"; e.weight = 0; r.evidence.push_back(e);
    }

void register_family_ioport() {
    VMD_METRIC_FN("io_port.vmware_backdoor", "io_port", 1.6f, mb_io_port_vmware_backdoor);

    VMD_METRIC_FN("io_port.qemu_fwcfg", "io_port", 1.0f, mb_io_port_qemu_fwcfg);

    VMD_METRIC_FN("io_port.hb_port", "io_port", 0.8f, mb_io_port_hb_port);
}

} // namespace vmd
