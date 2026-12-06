#!/usr/bin/env python3
# ============================================================================
# THANOS_PLUS_HARDCORE — ana veri çıkarma aracı (v2)
# 95 depodan TÜM algoritmik varlıkları çıkarır.
# ============================================================================
import re, os, json, zipfile

DEV = '/home/z/my-project/scripts/devrepos'
FRESH_DIE = '/tmp/die_src'
OUT = '/home/z/my-project/scripts/thanos_hardcore/signatures'
DOSX = os.path.join(DEV, 'horsicq__Detect-It-Easy/db/PE/__GenericHeuristicAnalysis_By_DosX.7.sg')
NFD = '/tmp/specabstract/modules/nfd_pe.cpp'

os.makedirs(OUT, exist_ok=True)
report = {}
src = open(DOSX, encoding='utf-8', errors='replace').read()

# ---------------------------------------------------------------------------
# yardımcılar
# ---------------------------------------------------------------------------
def find_js_array(name, text):
    """'var NAME = [' ... '];' bloğunu köşeli-ayraç sayarak bulur."""
    m = re.search(r'var\s+' + re.escape(name) + r'\s*=\s*\[', text)
    if not m: return None
    i = m.end() - 1  # '[' konumu
    depth = 0
    for k in range(i, min(i + 400000, len(text))):
        c = text[k]
        if c == '[': depth += 1
        elif c == ']':
            depth -= 1
            if depth == 0:
                return text[i + 1:k]
    return None

def find_js_array_marker(name, text):
    """'const NAME = [' ... ']' (var olmayan) bloklar için."""
    m = re.search(r'(?:const|var)\s+' + re.escape(name) + r'\s*=\s*\[', text)
    if not m: return None
    i = m.end() - 1
    depth = 0
    for k in range(i, min(i + 400000, len(text))):
        c = text[k]
        if c == '[': depth += 1
        elif c == ']':
            depth -= 1
            if depth == 0:
                return text[i + 1:k]
    return None

def split_top(body):
    """Köşeli parantez gövdesini üst-düzey virgüllerden böler."""
    parts, depth, cur, instr = [], 0, '', False
    i = 0
    while i < len(body):
        c = body[i]
        if instr:
            cur += c
            if c == '\\':
                cur += body[i + 1] if i + 1 < len(body) else ''
                i += 2
                continue
            if c == '"': instr = False
            i += 1
            continue
        if c == '"':
            instr = True; cur += c
        elif c in '[(':
            depth += 1; cur += c
        elif c in ')]':
            depth -= 1; cur += c
        elif c == ',' and depth == 0:
            parts.append(cur.strip()); cur = ''
        else:
            cur += c
        i += 1
    if cur.strip(): parts.append(cur.strip())
    return parts

def strip_comment(tok):
    """Satır-başı yorumlarını atar, satır-sonu yorumlarını (tırnak dışını) temizler."""
    keep = []
    for ln in tok.split('\n'):
        s = ln.strip()
        if s.startswith('//'):
            continue
        idx = ln.find('//')
        while idx != -1:
            if ln[:idx].count('"') % 2 == 0:   # tırnak dışı
                ln = ln[:idx]
                break
            idx = ln.find('//', idx + 2)
        keep.append(ln)
    return ('\n'.join(keep)).strip().rstrip(',').strip()

def spaced(hexstr):
    """PEiD userdb kuralı: bayt çiftleri arası boşluk (C++ parser buna göre)."""
    h = re.sub(r'\s', '', hexstr).upper()
    return ' '.join(h[i:i+2] for i in range(0, len(h) - len(h) % 2, 2))

def unq(s):
    s = s.strip()
    if s in ('null', ''): return None
    try: return json.loads(s)
    except Exception: return s.strip('"')

def parse_dosx_dict(name, text):
    """[Name, Version, Sigs...] sözlüklerini ayrıştırır."""
    body = find_js_array(name, text)
    rows = []
    if body is None: return rows
    for entry in split_top(body):
        entry = strip_comment(entry)
        if not entry.startswith('['): continue
        inner = entry[1:-1] if entry.endswith(']') else entry[1:]
        fields = split_top(inner)
        fields = [strip_comment(f) for f in fields if strip_comment(f)]
        if len(fields) < 3: continue
        sigs_raw = ', '.join(fields[2:])
        rows.append({'name': unq(fields[0]), 'ver': unq(fields[1]), 'sigs_raw': sigs_raw})
    return rows

def sigs_from_raw(raw):
    """'str' | /regex/i | [a, b] karışımını listeye döker."""
    out = []
    for m in re.finditer(r'("(?:[^"\\]|\\.)*"|/(?:[^/\\]|\\.)*/[a-z]*)', raw):
        out.append(m.group(1))
    return out

# 1) DosX sözlükleri
dosx_hashes = parse_dosx_dict('dbCollectionOfHashesDict', src)
dosx_sections = parse_dosx_dict('dbCollectionOfSectionNamesDict', src)
dosx_resources = parse_dosx_dict('dbCollectionOfResourceNamesDict', src)
dosx_netobj = parse_dosx_dict('dbCollectionOfObjectNamesDict', src)
dosx_generic = parse_dosx_dict('dbCollectionOfGenericSectionsDict', src)
report['dosx_dicts'] = {'hashes': len(dosx_hashes), 'sections': len(dosx_sections),
                        'resources': len(dosx_resources), 'netobj': len(dosx_netobj),
                        'generic': len(dosx_generic)}

# fake section sözlüğü (farklı biçim: [Name, sig] → "fake X" eşlemesi)
fake_secs = []
m = re.search(r'var dbCollectionOfFakeSectionNamesDict = \[(.*?)\];\s*\n', src, re.S)
if m:
    for mm in re.finditer(r'\[\s*("(?:[^"\\]|\\.)*")\s*,\s*("(?:[^"\\]|\\.)*"|/(?:[^/\\]|\\.)*/[a-z]*|\[[^\]]*\])\s*\]', m.group(1) + ']'):
        fake_secs.append({'name': unq(mm.group(1)), 'sig': mm.group(2)})
report['dosx_fake_sections'] = len(fake_secs)

# SFX overlay desenleri (köşeli-ayraç güvenli)
m = find_js_array_marker('overlayPatterns', src)
sfx_overlay = re.findall(r'"([^"]+)"', m) if m else []
report['dosx_sfx_overlay'] = len(sfx_overlay)

m = find_js_array_marker('sfxEntries', src)
sfx_ep = []
if m:
    for line in m.split('\n'):
        line = line.strip()
        if not line or line.startswith('//'): continue
        mm = re.match(r'"([0-9A-Fa-f$?.]+)"', line)
        if mm: sfx_ep.append(mm.group(1))
report['dosx_sfx_ep'] = len(sfx_ep)

# packer EP desenleri + aile bilgisi
m = re.search(r'const entries = \[\n(.*?)\n\s*\];', src, re.S)
pk_ep = []
if m:
    for mm in re.finditer(r'"([0-9A-Fa-f$?.]+)"\s*,\s*//\s*samples? by:\s*(.+)', m.group(1)):
        pk_ep.append((mm.group(1), mm.group(2).strip()))
report['dosx_packer_ep'] = len(pk_ep)

# .NET crypto/compression sınıfları
m = re.search(r'const cryptoClasses = \[(.*?)\];', src, re.S)
net_crypto = re.findall(r'"([^"]+)"', m.group(1)) if m else []
m = re.search(r'const compressionClasses = \[(.*?)\];', src, re.S)
net_comp = re.findall(r'"([^"]+)"', m.group(1)) if m else []
report['dosx_net_classes'] = {'crypto': len(net_crypto), 'compression': len(net_comp)}

# ---------------------------------------------------------------------------
# 2) SpecAbstract (NFD) import-hash tabloları
# ---------------------------------------------------------------------------
nfd = open(NFD, encoding='utf-8', errors='replace').read()
names_map = dict(re.findall(r'RECORD_NAME_(\w+)\s*=\s*"([^"]*)"', nfd))

def nfd_table(name, nfields):
    i = nfd.find(name + '[] = {')
    if i < 0: return []
    j = nfd.find('\n};', i)
    seg = nfd[i:j]
    out = []
    if nfields == 2:  # hash64 + hash32
        pat = r'\{\{(.*?)\}\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*\}'
    else:             # idx + hash
        pat = r'\{\{(.*?)\}\s*,\s*(-?(?:0x[0-9a-fA-F]+|\d+))\s*,\s*(0x[0-9a-fA-F]+)\s*\}'
    for m in re.finditer(pat, seg):
        meta = m.group(1)
        code = re.search(r'RECORD_NAME_(\w+)', meta)
        nm = re.search(r'RECORD_NAME_\w+,\s*"([^"]*)"', meta)
        vers = re.findall(r'"[^"]*"', meta)
        ver_s = nm.group(1) if nm else ''                     # RECORD_NAME'ten sonraki ilk dize = sürüm
        opts = vers[-1].strip('"') if len(vers) >= 2 else ''
        typ = re.search(r'RECORD_TYPE_(\w+)', meta)
        ft = re.search(r'FT_(\w+)', meta)
        cname = names_map.get(code.group(1), code.group(1)) if code else '?'
        rec = {'name': cname,
               'ver': ver_s, 'opts': opts,
               'type': typ.group(1).lower() if typ else '', 'ft': ft.group(1) if ft else ''}
        if nfields == 2:
            rec['hash64'] = int(m.group(2), 16); rec['hash32'] = int(m.group(3), 16)
        else:
            rec['idx'] = int(m.group(2), 0); rec['hash'] = int(m.group(3), 16)
        out.append(rec)
    return out

nfd_importhash = nfd_table('_PE_importhash_records', 2)
nfd_armadillo = nfd_table('_PE_importhash_records_armadillo', 2)
nfd_poshash = nfd_table('_PE_importpositionhash_records', 3)
report['nfd_tables'] = {'importhash': len(nfd_importhash), 'armadillo': len(nfd_armadillo),
                        'poshash': len(nfd_poshash)}

# ---------------------------------------------------------------------------
# 3) TÜM DIE .sg compareEP/compare
# ---------------------------------------------------------------------------
def die_sgs(root):
    out = []
    for dirpath, dirs, files in os.walk(root):
        if '.git' in dirpath: continue
        for f in files:
            if f.endswith('.sg'):
                out.append(os.path.join(dirpath, f))
    return out

dbs = {
    'horsicq': os.path.join(DEV, 'horsicq__Detect-It-Easy/db'),
    '0netdbg': os.path.join(DEV, '0netdbg__Detect-It-Easy/db'),
    'JNACHO2001': os.path.join(DEV, 'JNACHO2001__Detect-It-Easy/db'),
    'sunzu94': os.path.join(DEV, 'sunzu94__Detect-It-Easy/db'),
    'DIE-fresh': os.path.join(FRESH_DIE, 'db'),
}

def sg_format(path):
    p = path.replace('\\', '/')
    if '/PE/' in p or '/PE_DOTNET/' in p: return 'pe'
    if '/ELF/' in p: return 'elf'
    if '/MACH/' in p: return 'macho'
    if '/MSDOS/' in p: return 'msdos'
    if '/LE/' in p or '/LX/' in p or '/NE/' in p: return 'le'
    return None

def norm_sig(hexstr):
    h = re.sub(r'[\s]', '', hexstr)
    h = h.replace('$', '????????')   # dword joker (DIE)
    h = h.replace('.', '??')         # bayt joker (DIE)
    if not re.fullmatch(r'[0-9A-Fa-f?]+', h) or len(h) < 8 or len(h) % 2:
        return None
    return h.upper()

all_ep, all_cmp = {}, {}
per_db_counts = {}
for dbname, dbroot in dbs.items():
    if not os.path.isdir(dbroot): continue
    cnt = 0
    for sg in die_sgs(dbroot):
        fmt = sg_format(sg)
        if not fmt: continue
        try:
            txt = open(sg, encoding='utf-8', errors='replace').read()
        except OSError:
            continue
        base = os.path.basename(sg)[:-3]
        for m in re.finditer(r'compareEP\(\s*"([0-9A-Fa-f$?\*\.\s]+)"', txt):
            hx = norm_sig(m.group(1))
            if hx:
                all_ep.setdefault((fmt, hx), set()).add(base); cnt += 1
        for m in re.finditer(r'compare\(\s*"([0-9A-Fa-f$?\*\.\s]+)"\s*,\s*([^)]+?)\)', txt):
            hx = norm_sig(m.group(1))
            if hx:
                all_cmp.setdefault((fmt, hx, m.group(2).strip()[:40]), set()).add(base); cnt += 1
    per_db_counts[dbname] = cnt
report['die_ep_unique'] = len(all_ep)
report['die_cmp_unique'] = len(all_cmp)
report['die_per_db'] = per_db_counts

# ---------------------------------------------------------------------------
# 4) crypto_signature.yar (düzgün YARA ayrıştırıcı)
# ---------------------------------------------------------------------------
def parse_yara_file(path):
    txt = open(path, encoding='utf-8', errors='replace').read()
    rules = []
    # kural bloklarını yakala: rule NAME { ... }  (iç içe süslü yok — strings hexleri ayrı işlenir)
    for m in re.finditer(r'rule\s+(\w+)\s*(?::\s*[^{]+)?\{', txt):
        rname = m.group(1)
        start = m.end()
        # blok sonu: sonraki 'rule' veya EOF
        nxt = re.search(r'\nrule\s+\w+', txt[start:])
        end = start + nxt.start() if nxt else len(txt)
        body = txt[start:end]
        d = re.search(r'description\s*=\s*"([^"]*)"', body)
        hexes, strs = [], []
        for hm in re.finditer(r'\$(\w*)\s*=\s*\{([^}]*)\}', body):
            hx = norm_sig(hm.group(2))
            if hx: hexes.append(hx)
        for sm in re.finditer(r'\$(\w*)\s*=\s*"([^"]{4,80})"', body):
            strs.append(sm.group(2))
        if hexes or strs:
            rules.append({'rule': rname, 'desc': d.group(1) if d else '', 'hex': hexes, 'strs': strs})
    return rules

crypto_rules = parse_yara_file(os.path.join(FRESH_DIE, 'yara_rules/crypto_signature.yar'))
comp_rules = parse_yara_file(os.path.join(FRESH_DIE, 'yara_rules/packer_compiler_signatures.yar'))
report['crypto_rules'] = len(crypto_rules)
report['compiler_rules'] = len(comp_rules)

# 5) K-atc antidebug_antivm.yar
antidebug = []
try:
    with zipfile.ZipFile(os.path.join(DEV, 'K-atc__PEiD/data/rules.zip')) as z:
        ady = z.read('rules/Antidebug_AntiVM/antidebug_antivm.yar').decode('utf-8', errors='replace')
    seen = set()
    for s in re.findall(r'\$\w+\s*=\s*"([^"]{4,60})"', ady):
        if s not in seen:
            seen.add(s); antidebug.append(s)
except Exception as e:
    report['antidebug_error'] = str(e)
report['antidebug_markers'] = len(antidebug)

# ---------------------------------------------------------------------------
# 6) master DB v3
# ---------------------------------------------------------------------------
def load_userdb(path, source, out):
    try:
        txt = open(path, encoding='utf-8', errors='replace').read()
    except OSError:
        return 0
    n = 0
    for m in re.finditer(r'\[([^\n]+?)\]\n((?:;[^\n]*\n)*)signature\s*=\s*([0-9A-Fa-f?\s]+?)\nep_only\s*=\s*(\w+)', txt):
        name, sig, epo = m.group(1).strip(), m.group(3), m.group(4)
        hx = re.sub(r'\s', '', sig).upper()
        if not re.fullmatch(r'[0-9A-F?]+', hx) or len(hx) < 8 or len(hx) % 2:
            continue
        out.append({'name': name, 'sig': hx, 'ep': epo == 'true', 'src': source})
        n += 1
    return n

sigs = []
n1 = load_userdb(os.path.join(OUT, 'peid_master.sig'), 'master_v2', sigs)
n2 = load_userdb(os.path.join(DEV, 'cylance__PyPackerDetect/deps/peid/signatures_long.txt'), 'cylance_long', sigs)
n3 = load_userdb(os.path.join(DEV, 'cylance__PyPackerDetect/deps/peid/signatures_short.txt'), 'cylance_short', sigs)
n4 = load_userdb(os.path.join(DEV, 'horsicq__Detect-It-Easy/peid_rules/PE/userdb.txt'), 'die_userdb', sigs)
report['merged_records'] = {'v2_master': n1, 'cylance_long': n2, 'cylance_short': n3, 'die_userdb': n4}

MIN_DIE_SIG = 12   # hex karakter (=6 bayt) — daha kısa DIE desenleri bağımsız imza olarak FP üretir
                          # (DosX 'entries' listesindeki 2-4 baytlık desenler H+ motorunda zayıf sinyaldir)
n_dropped_short = 0
for (fmt, hx), names in all_ep.items():
    fam = sorted(names)[0]
    if len(hx) < MIN_DIE_SIG:
        n_dropped_short += 1
        continue
    sigs.append({'name': f'DIE {fam}', 'sig': hx, 'ep': True, 'src': f'die_sg_{fmt}', 'fmt': fmt})
report['die_ep_dropped_short'] = n_dropped_short

merged = {}
for s in sigs:
    key = (s.get('fmt', 'pe'), s['sig'], s['ep'])
    if key in merged:
        merged[key]['names'].add(s['name']); merged[key]['srcs'].add(s['src'])
    else:
        merged[key] = {'sig': s['sig'], 'ep': s['ep'], 'fmt': s.get('fmt', 'pe'),
                       'names': {s['name']}, 'srcs': {s['src']}}
report['master_v3_unique'] = len(merged)

# ---------------------------------------------------------------------------
# çıktılar
# ---------------------------------------------------------------------------
with open(os.path.join(OUT, 'hardcore_extract.json'), 'w', encoding='utf-8') as f:
    json.dump({
        'dosx_hashes': dosx_hashes, 'dosx_sections': dosx_sections,
        'dosx_resources': dosx_resources, 'dosx_netobj': dosx_netobj,
        'dosx_generic': dosx_generic,
        'dosx_sfx_overlay': sfx_overlay, 'dosx_sfx_ep': sfx_ep,
        'dosx_packer_ep': pk_ep, 'dosx_fake_sections': fake_secs,
        'net_crypto': net_crypto, 'net_comp': net_comp,
        'nfd_importhash': nfd_importhash, 'nfd_armadillo': nfd_armadillo,
        'nfd_poshash': nfd_poshash,
        'crypto_rules': crypto_rules, 'comp_rules': comp_rules,
        'antidebug_strs': antidebug,
        'all_cmp': [{'fmt': k[0], 'sig': k[1], 'off': k[2], 'names': sorted(v)} for k, v in all_cmp.items()],
    }, f, ensure_ascii=False, indent=0)

with open(os.path.join(OUT, 'peid_master_v3.sig'), 'w', encoding='utf-8') as f:
    f.write('; THANOS_PLUS_HARDCORE master imza DB v3\n')
    f.write('; %d ozgun imza (v2 master + cylance long/short + DIE userdb + tum DIE .sg compareEP)\n' % len(merged))
    for v in sorted(merged.values(), key=lambda x: (x['fmt'], x['ep'], x['sig'])):
        names = sorted(v['names'])
        main = names[0]
        if len(names) > 1:
            main += ' |+%d' % (len(names) - 1)
        f.write('[%s]\nsignature = %s\nep_only = %s\n' % (main, spaced(v['sig']), 'true' if v['ep'] else 'false'))
        if v['fmt'] != 'pe':
            f.write('; format = %s\n' % v['fmt'])

# crypto sabitleri ayrı katman (tam-dosya taraması)
with open(os.path.join(OUT, 'crypto_constants.sig'), 'w', encoding='utf-8') as f:
    f.write('; THANOS_PLUS_HARDCORE — kripto sabit katmani\n')
    f.write('; kaynak: DIE yara_rules/crypto_signature.yar (GPLv2, _pusher_) — 124 kural\n')
    f.write('; + K-atc Crypto/ kurallari (ayni kaynak ailesi)\n')
    n = 0
    for r in crypto_rules:
        for hx in r['hex']:
            if len(hx) >= 16:
                f.write('[Crypto::%s]\nsignature = %s\nep_only = false\n' % (r['rule'], spaced(hx)))
                n += 1
    report['crypto_sigs_written'] = n

print(json.dumps(report, indent=1, ensure_ascii=False))
