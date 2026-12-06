#!/usr/bin/env python3
# ============================================================================
# hardcore_gen_inc.py — hardcore_extract.json → C++ .inc tabloları + imza dosyaları
# ============================================================================
import json, re, os

SIG = '/home/z/my-project/scripts/thanos_hardcore/signatures'
d = json.load(open(os.path.join(SIG, 'hardcore_extract.json'), encoding='utf-8'))

def cstr(s):
    if s is None: return 'nullptr'
    # karakter-bazlı: \uXXXX -> C++ \xNN kaçışı, \ -> \\, " -> \"
    out, i = [], 0
    while i < len(s):
        m = re.match(r'\\u([0-9a-fA-F]{4})', s[i:])
        if m:
            out.append('\\x%02x' % int(m.group(1), 16))
            i += 6
            continue
        c = s[i]
        if c == '\\': out.append('\\\\')
        elif c == '"': out.append('\\"')
        else: out.append(c)
        i += 1
    res = '"' + ''.join(out) + '"'
    res = res.replace('??', '?\\?')
    return res

def die_notation_to_hex(pat):
    """DIE imza gösterimini (hex + 'ASCII') düz hex'e çevirir."""
    out = []
    i = 0
    while i < len(pat):
        c = pat[i]
        if c == "'":
            j = pat.find("'", i + 1)
            if j < 0: return None
            for ch in pat[i + 1:j]:
                out.append('%02X' % ord(ch))
            i = j + 1
        elif c in '0123456789ABCDEFabcdef' and i + 1 < len(pat) and pat[i+1] in '0123456789ABCDEFabcdef?':
            out.append((c + pat[i+1]).upper())
            i += 2
        elif c == '?':
            if i + 1 < len(pat) and pat[i+1] == '?':
                out.append('??'); i += 2
            else:
                out.append('?'); i += 1
        elif c in '$.':
            out.append('????????' if c == '$' else '??')
            i += 1
        else:
            i += 1
    h = ''.join(out)
    if not re.fullmatch(r'[0-9A-F?]+', h) or len(h) < 8 or len(h) % 2:
        return None
    return h

# ---------------------------------------------------------------------------
# importhash_tables.inc
# ---------------------------------------------------------------------------
L = []
L.append('// THANOS_PLUS_HARDCORE — import-hash tabloları (otomatik üretim)')
L.append('// Kaynaklar: SpecAbstract nfd_pe.cpp (MIT) + DosX __GenericHeuristicAnalysis_By_DosX.7.sg')
L.append('// Hash algoritması: XBinary::getStringCustomCRC32 — CRC32C (poly 0x82f63b78, init 0, final ~)')
L.append('//   hash32  = crc32c(concat("Lib"+"Func" tüm importlar))     [xpe.cpp:2736]')
L.append('//   hash64  = topla(crc32c("Lib Func"))                      [xpe.cpp:2718]')
L.append('//   posHash = crc32c(concat(Funcs)) DLL başına, DLL indexi   [xpe.cpp:3321]')
L.append('#pragma once')
L.append('namespace thanos { namespace importhash {')
L.append('')
L.append('// {isim, sürüm, tip(0=packer,1=cryptor,2=protector), hash64, hash32}')
L.append('struct PairRec { const char* name; const char* ver; int type; uint64_t h64; uint32_t h32; };')
L.append('inline const PairRec kPairs[] = {')
n = 0
for r in d['nfd_importhash']:
    L.append('  {%s, %s, %d, 0x%x, 0x%08x},  // NFD' % (cstr(r['name']), cstr(r['ver'] or ''), {'packer':0,'cryptor':1,'protector':2,'protection':3}.get(r['type'], 0), r['hash64'], r['hash32']))
    n += 1
L.append('};')
L.append('inline const size_t kPairsN = %d;' % n)
L.append('')
L.append('// Armadillo (hash64,hash32) çiftleri — SpecAbstract _PE_importhash_records_armadillo')
L.append('inline const PairRec kArmadillo[] = {')
n = 0
for r in d['nfd_armadillo']:
    L.append('  {%s, %s, 2, 0x%x, 0x%08x},  // NFD-armadillo' % (cstr(r['name']), cstr(r['ver'] or ''), r['hash64'], r['hash32']))
    n += 1
L.append('};')
L.append('inline const size_t kArmadilloN = %d;' % n)
L.append('')
L.append('// {isim, sürüm, tip, dllIndex(-1=herhangi), posHash} — NFD _PE_importpositionhash_records')
L.append('struct PosRec { const char* name; const char* ver; int type; int idx; uint32_t hash; };')
L.append('inline const PosRec kPos[] = {')
n = 0
def _idx32(v):
    try: v = int(v)
    except (TypeError, ValueError): return -1
    return v - 0x100000000 if v > 0x7FFFFFFF else v
for r in d['nfd_poshash']:
    L.append('  {%s, %s, %d, %d, 0x%08x},  // NFD-pos' % (cstr(r['name']), cstr(r['ver'] or ''), {'packer':0,'cryptor':1,'protector':2,'protection':3}.get(r['type'], 0), _idx32(r['idx']), r['hash']))
    n += 1
L.append('')
# DosX hash dict (ayrı tip kodlaması: type 0=packer 1=cryptor 2=protector)
def idx32(v):
    try: v = int(v)
    except (TypeError, ValueError): return -1
    return v - 0x100000000 if v > 0x7FFFFFFF else v

n2 = 0
for r in d['dosx_hashes']:
    hs = r['hashes'] if isinstance(r.get('hashes'), list) else []
    # sigs_raw'dan çıkar
    raw = r.get('sigs_raw', '')
    for hm in re.finditer(r'0x[0-9a-fA-F]+', raw):
        hs.append(int(hm.group(0), 16))
    idx_m = re.match(r'^(-?\d+)', raw.strip())
    idx = int(idx_m.group(1)) if idx_m else -1
    for h in hs:
        L.append('  {%s, %s, %s, %d, 0x%08x},  // DosX' % (cstr(r['name']), cstr(r['ver'] or ''), r.get('type_raw', '0'), idx32(idx), h))
        n2 += 1
L.append('};')
L.append('inline const size_t kPosN = %d;' % (n + n2))
L.append('')
L.append('}} // namespace')
open(os.path.join(SIG, 'importhash_tables.inc'), 'w').write('\n'.join(L) + '\n')
print('importhash_tables.inc: %d pairs + %d armadillo + %d pos' % (
    len(d['nfd_importhash']), len(d['nfd_armadillo']), len(d['nfd_poshash']) + sum(
        len(re.findall(r'0x[0-9a-fA-F]+', r.get('sigs_raw', ''))) for r in d['dosx_hashes'])))

# ---------------------------------------------------------------------------
# dosx_tables.inc — section/resource/netobj/fake/net-crypto/sfx/packer-ep
# ---------------------------------------------------------------------------
def sigs_of(raw):
    return re.findall(r'("(?:[^"\\]|\\.)*"|/(?:[^/\\]|\\.)*/[a-z]*)', raw)

L = []
L.append('// THANOS_PLUS_HARDCORE — DosX .sg sözlük tabloları (otomatik üretim)')
L.append('// Kaynak: DIE db/PE/__GenericHeuristicAnalysis_By_DosX.7.sg (DosX, GPL-2.0)')
L.append('#pragma once')
L.append('namespace thanos { namespace dosx {')
L.append('')
# section sözlüğü — desen: "str" tam/harf-duyarsız eşleşme, /re/ regex
L.append('// Bölüm adı sözlüğü: {isim, sürüm, desen (string veya mini-regex), regexMi}')
L.append('struct NameSig { const char* name; const char* ver; const char* pat; bool isRe; };')
L.append('inline const NameSig kSections[] = {')
n = 0
for r in d['dosx_sections']:
    for s in sigs_of(r.get('sigs_raw', '')):
        if s.startswith('/'):
            L.append('  {%s, %s, %s, true},' % (cstr(r['name']), cstr(r['ver'] or ''), cstr(s)))
        else:
            v = json.loads(s)
            L.append('  {%s, %s, %s, false},' % (cstr(r['name']), cstr(r['ver'] or ''), cstr(v)))
        n += 1
L.append('};')
L.append('inline const size_t kSectionsN = %d;' % n)
L.append('')
L.append('// Kaynak adı sözlüğü')
L.append('inline const NameSig kResources[] = {')
n = 0
for r in d['dosx_resources']:
    for s in sigs_of(r.get('sigs_raw', '')):
        if s.startswith('/'):
            L.append('  {%s, %s, %s, true},' % (cstr(r['name']), cstr(r['ver'] or ''), cstr(s)))
        else:
            v = json.loads(s)
            L.append('  {%s, %s, %s, false},' % (cstr(r['name']), cstr(r['ver'] or ''), cstr(v)))
        n += 1
L.append('};')
L.append('inline const size_t kResourcesN = %d;' % n)
L.append('')
L.append('// .NET nesne adı sözlüğü (kod yürütmede yer alan meta veri adları)')
L.append('inline const NameSig kNetObjects[] = {')
n = 0
for r in d['dosx_netobj']:
    for s in sigs_of(r.get('sigs_raw', '')):
        if s.startswith('/'):
            L.append('  {%s, %s, %s, true},' % (cstr(r['name']), cstr(r['ver'] or ''), cstr(s)))
        else:
            v = json.loads(s)
            L.append('  {%s, %s, %s, false},' % (cstr(r['name']), cstr(r['ver'] or ''), cstr(v)))
        n += 1
L.append('};')
L.append('inline const size_t kNetObjectsN = %d;' % n)
L.append('')
L.append('// Sahte-bölüm dedektörü: küçük harfli aracı adları = sahte iz')
L.append('inline const NameSig kFakeSections[] = {')
n = 0
for r in d['dosx_fake_sections']:
    for s in sigs_of(r['sig'] or ''):
        if s.startswith('/'):
            L.append('  {%s, nullptr, %s, true},' % (cstr('fake ' + (r['name'] or '')), cstr(s)))
        else:
            try:
                v = json.loads(s)
            except Exception:
                continue
            L.append('  {%s, nullptr, %s, false},' % (cstr('fake ' + (r['name'] or '')), cstr(v)))
        n += 1
L.append('};')
L.append('inline const size_t kFakeSectionsN = %d;' % n)
L.append('')
L.append('// .NET kripto/sıkıştırma sınıfları (System.Security.Cryptography / System.IO.Compression)')
L.append('inline const char* kNetCryptoClasses[] = {' + ', '.join(cstr(x) for x in d['net_crypto']) + '};')
L.append('inline const char* kNetCompressionClasses[] = {' + ', '.join(cstr(x) for x in d['net_comp']) + '};')
L.append('')
# SFX overlay desenleri → hex
L.append('// SFX overlay magic desenleri (DIE gösterimi → hex)')
n = 0
L.append('struct HexPat { const char* name; const char* hex; };')
L.append('inline const HexPat kSfxOverlay[] = {')
for p in d['dosx_sfx_overlay']:
    h = die_notation_to_hex(p)
    if h:
        L.append('  {"SFX overlay (%s)", %s},' % (p.replace('"', '')[:20], cstr(h)))
        n += 1
L.append('};')
L.append('inline const size_t kSfxOverlayN = %d;' % n)
L.append('')
# SFX EP + packer EP desenleri
def hexpat_list(name, pats, arr):
    L.append('inline const HexPat %s[] = {' % arr)
    n = 0
    for p in pats:
        h = die_notation_to_hex(p[0] if isinstance(p, (list, tuple)) else p)
        if h:
            label = (p[1][:28] if isinstance(p, (list, tuple)) and len(p) > 1 else 'EP pattern')
            L.append('  {%s, %s},' % (cstr(label), cstr(h)))
            n += 1
    L.append('};')
    L.append('inline const size_t %sN = %d;' % (arr, n))
    return n

n1 = hexpat_list('sfx', d['dosx_sfx_ep'], 'kSfxEP')
n2 = hexpat_list('pk', d['dosx_packer_ep'], 'kPackerEP')
L.append('')
L.append('// Anti-analizi dize işaretleyicileri (K-atc rules.zip Antidebug_AntiVM — 461 dize)')
L.append('inline const char* kAntiAnalysis[] = {')
n = 0
for s in d['antidebug_strs']:
    if 3 < len(s) < 70:
        L.append('  %s,' % cstr(s))
        n += 1
L.append('};')
L.append('inline const size_t kAntiAnalysisN = %d;' % n)
L.append('')
# derleyici YARA kuralları (hex + dize)
L.append('// Derleyici/paketleyici YARA desenleri (DIE packer_compiler_signatures.yar)')
L.append('inline const HexPat kCompilerHex[] = {')
n = 0
for r in d['comp_rules']:
    for h in r['hex']:
        if len(h) >= 16:
            L.append('  {%s, %s},' % (cstr(r['rule']), cstr(h)))
            n += 1
L.append('};')
L.append('inline const size_t kCompilerHexN = %d;' % n)
L.append('inline const char* kCompilerStrs[][2] = {')
n = 0
for r in d['comp_rules']:
    for s in r['strs']:
        L.append('  {%s, %s},' % (cstr(r['rule']), cstr(s)))
        n += 1
L.append('};')
L.append('inline const size_t kCompilerStrsN = %d;' % n)
L.append('')
L.append('}} // namespace')
open(os.path.join(SIG, 'dosx_tables.inc'), 'w').write('\n'.join(L) + '\n')
print('dosx_tables.inc: sections=%d resources=%d netobj=%d fake=%d sfxov=%d sfxep=%d pkep=%d anti=%d compH=%d compS=%d' % (
    len(d['dosx_sections']), len(d['dosx_resources']), len(d['dosx_netobj']),
    len(d['dosx_fake_sections']), n, n1, n2, 0, 0, 0))

# ---------------------------------------------------------------------------
# imza dosyaları: peid_master_v3.sig (PE) + die_fmt_sigs.sig (elf/macho/msdos/le)
# ---------------------------------------------------------------------------
pe_sigs, fmt_sigs = {}, {}
def add(store, key, name, src):
    if key in store:
        store[key]['names'].add(name)
    else:
        store[key] = {'names': {name}}

# v2 master zaten PE odaklı; v3 çıkarımından fmt'e göre ayır
for line_rec in re.finditer(r'\[([^\n]+?)\]\n((?:;[^\n]*\n)*)signature\s*=\s*([0-9A-Fa-f?\s]+?)\nep_only\s*=\s*(\w+)((?:\n; format = (\w+))?)',
                            open(os.path.join(SIG, 'peid_master_v3.sig'), encoding='utf-8', errors='replace').read()):
    pass  # v3 dosyası zaten yazıldı; burada fmt ayrımı yeniden yapılacak

# yeniden: extract json'dan değil, doğrudan kaynaklardan (extract zaten v3 yazdı)
# fmt etiketli kayıtları v3'ten ayır
txt = open(os.path.join(SIG, 'peid_master_v3.sig'), encoding='utf-8', errors='replace').read()
blocks = re.findall(r'\[([^\n]+?)\]\nsignature = ([0-9A-F? ]+?)\nep_only = (true|false)\n(?:; format = (\w+)\n)?', txt)
pe_out, fmt_out = [], {}
for name, sig, ep, fmt in blocks:
    if fmt and fmt != 'pe':
        fmt_out.setdefault(fmt, []).append((name, sig, ep))
    else:
        pe_out.append((name, sig, ep))

with open(os.path.join(SIG, 'peid_master_v3.sig'), 'w', encoding='utf-8') as f:
    f.write('; THANOS_PLUS_HARDCORE master PE imza DB v3 — %d PE imzasi\n' % len(pe_out))
    f.write('; v2 master (7.084) + cylance long/short + DIE userdb + tum DIE .sg PE compareEP\n')
    def _spaced(h):
        h = re.sub(r'\s', '', h).upper()
        return ' '.join(h[i:i+2] for i in range(0, len(h) - len(h) % 2, 2))
    for name, sig, ep in pe_out:
        f.write('[%s]\nsignature = %s\nep_only = %s\n' % (name, _spaced(sig), ep))

with open(os.path.join(SIG, 'die_fmt_sigs.sig'), 'w', encoding='utf-8') as f:
    total = sum(len(v) for v in fmt_out.values())
    f.write('; THANOS_PLUS_HARDCORE — DIE .sg cok-bicimli EP desenleri — %d imza\n' % total)
    for fmt, lst in sorted(fmt_out.items()):
        f.write('; ---- format = %s (%d) ----\n' % (fmt, len(lst)))
        for name, sig, ep in lst:
            f.write('[%s]\nsignature = %s\nep_only = %s\n; format = %s\n' % (name, _spaced(sig), ep, fmt))

# sabit-ofsetli compare() desenleri (msdos ağırlıklı) → die_fmt_sigs'a full-file olarak
n_cmp = 0
with open(os.path.join(SIG, 'die_fmt_sigs.sig'), 'a', encoding='utf-8') as f:
    for c in d['all_cmp']:
        if c['off'].lstrip('-').isdigit() or c['off'].startswith('0x'):
            f.write('[DIE %s @%s]\nsignature = %s\nep_only = false\n; format = %s\n' % (
                c['names'][0][:48], c['off'][:10], _spaced(c['sig']), c['fmt']))
            n_cmp += 1
print('peid_master_v3.sig (PE):', len(pe_out))
print('die_fmt_sigs.sig:', {k: len(v) for k, v in fmt_out.items()}, '+%d const-offset cmp' % n_cmp)
