#!/usr/bin/env python3
# fp_layer.py — D3 yanlış-pozitif katmanı: engine.cpp FP istisnası + report.cpp fp_note.
p = 'src/engine/engine.cpp'
s = open(p, encoding='utf-8').read()
old = """    if (rep.families_hit >= policy.families_for_vm && score >= policy.vm_threshold)
        rep.verdict = Verdict::VirtualMachine;
    else if (score >= policy.suspicious_threshold && rep.families_hit >= policy.families_for_suspicious)
        rep.verdict = Verdict::Suspicious;
    else
        rep.verdict = Verdict::Clean;"""
new = """    if (rep.families_hit >= policy.families_for_vm && score >= policy.vm_threshold)
        rep.verdict = Verdict::VirtualMachine;
    else if (score >= policy.suspicious_threshold && rep.families_hit >= policy.families_for_suspicious)
        rep.verdict = Verdict::Suspicious;
    else
        rep.verdict = Verdict::Clean;

    // ---- D3 yanlış-pozitif istisnası: Hyper-V kök-partisyon (konak-rolü) ---------
    // VMP core.cc:271-281 deseni: hipervizör biti + "Microsoft Hv" + 0x40000003.EBX
    // bit0 → MAKİNE KÖKTÜR (fiziksel konak; VBS/HVCI ya da Hyper-V sunucusu). Böyle
    // konaklarda hipervizör-bit YALNIZ başına aile kanıtıysa karar VM olamaz: kalan
    // aileler (DMI/SMBIOS/MAC/disk/WMI...) hiç kanıt vermiyorsa → Suspicious'a düşür
    // (FP matrisi — gerçek konak kalibrasyonu). Not rapora yazılır.
    bool root_partition = false;
    for (const auto& r : rep.results)
        if (r.id == "cpuid.hyperv_root_partition" && r.status == ObsStatus::Hit)
            root_partition = true;
    if (root_partition && rep.verdict == Verdict::VirtualMachine) {
        int non_cpuid_families = 0;
        for (const auto& [fam, hits] : family_hits)
            if (fam != "cpuid" && hits > 0) non_cpuid_families++;
        if (non_cpuid_families == 0) {
            rep.verdict = Verdict::Suspicious;
            rep.fp_note = "Hyper-V KOK-partisyon (0x40000003.EBX bit0) + cpuid disi aile kaniti yok "
                          "- fiziksel konak roludur (VBS/Hyper-V sunucusu): VM karari dusuruldu";
        }
    }"""
assert old in s
s = s.replace(old, new)
open(p, 'w', encoding='utf-8').write(s)
print("engine.cpp: FP istisnasi eklendi")

p = 'src/engine/report.cpp'
s = open(p, encoding='utf-8').read()
old = '''    std::snprintf(s, sizeof s, "skor=%.3f  karar=%s  (%.1f ms)", r.score,'''
new = '''    if (!r.fp_note.empty())
        o << "[fp] " << r.fp_note << "\\n";
    std::snprintf(s, sizeof s, "skor=%.3f  karar=%s  (%.1f ms)", r.score,'''
assert old in s
s = s.replace(old, new)
old2 = '''    o << "{\\"score\\":" << r.score << ",\\"verdict\\":\\"" << verdict_name(r.verdict)
      << "\\",\\"families_hit\\":" << r.families_hit'''
new2 = '''    std::string fpj = r.fp_note; // JSON kaçağından arındır
    for (char& ch : fpj) if (ch == '"' || ch == '\\\\') ch = ' ';
    o << "{\\"score\\":" << r.score << ",\\"verdict\\":\\"" << verdict_name(r.verdict)
      << "\\",\\"families_hit\\":" << r.families_hit
      << ",\\"fp_note\\":\\"" << fpj << "\\""'''
assert old2 in s
s = s.replace(old2, new2)
open(p, 'w', encoding='utf-8').write(s)
print("report.cpp: fp_note raporlanıyor")
