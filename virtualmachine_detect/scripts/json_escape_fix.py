#!/usr/bin/env python3
# json_escape_fix.py — JSON çıktısını katı geçerli yap: tüm dizeler kaçışlı.
p = 'src/engine/report.cpp'
s = open(p, encoding='utf-8').read()

old_head = """std::string format_json(const ScanReport& r) {
    std::ostringstream o;
    std::string fpj = r.fp_note; // JSON kaçağından arındır
    for (char& ch : fpj) if (ch == '"' || ch == '\\\\') ch = ' ';
    o << "{\\"score\\":" << r.score << ",\\"verdict\\":\\"" << verdict_name(r.verdict)"""
new_head = """std::string format_json(const ScanReport& r) {
    std::ostringstream o;
    // JSON kaçış yardımcısı: tırnak/ters-bölü/kontrol karakterleri (kanıt metinlerinde
    // ham " tırnaklar olur — çıktı katı JSON olmalı).
    auto esc = [](const std::string& in) {
        std::string out;
        out.reserve(in.size() + 8);
        for (char ch : in) {
            switch (ch) {
                case '"':  out += "\\\\\\"";  break;
                case '\\\\': out += "\\\\\\\\"; break;
                case '\\n': out += "\\\\n";   break;
                case '\\r': out += "\\\\r";   break;
                case '\\t': out += "\\\\t";   break;
                default:
                    if ((unsigned char)ch < 0x20) { /* kontrol: at */ }
                    else out += ch;
            }
        }
        return out;
    };
    const std::string fpj = esc(r.fp_note);
    o << "{\\"score\\":" << r.score << ",\\"verdict\\":\\"" << verdict_name(r.verdict)"""
assert old_head in s, "json head bulunamadı"
s = s.replace(old_head, new_head)

old_ev = """            o << "{\\"detail\\":\\"" << e.detail.substr(0, 160) << "\\",\\"weight\\":" << e.weight << "}";"""
new_ev = """            o << "{\\"detail\\":\\"" << esc(e.detail.substr(0, 160)) << "\\",\\"weight\\":" << e.weight << "}";"""
assert old_ev in s, "evidence satırı bulunamadı"
s = s.replace(old_ev, new_ev)
open(p, 'w', encoding='utf-8').write(s)
print("JSON kaçışları uygulandı")
