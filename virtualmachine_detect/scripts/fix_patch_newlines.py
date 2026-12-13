#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""fix_patch_newlines.py — patch_hardcore_theme.py'deki iki yeni-metin kapanışına
satır sonu ekler (HOT_FUNC ve src-iskelet sonu; gh_hardcore.py'de yapışmayı önler)."""
P = "/home/z/my-project/scripts/patch_hardcore_theme.py"
t = open(P, encoding="utf-8").read()

a = 'vmx", re.I)\'\'\')'          # HOT_FUNC yeni metni: ...re.I)'''  (yapışık)
b = 'vmx", re.I)\n\'\'\')'        # ...re.I) sonra satır sonu, sonra ''' kapanisi
assert a in t, "HOT_FUNC kapanisi yok"
t = t.replace(a, b, 1)

c = 'reqs if r) + "\\\\n")\'\'\')'  # src-iskelet yeni metni: ..."\\n")'''  (yapışık)
d = 'reqs if r) + "\\\\n")\n\'\'\')'
assert c in t, "src-iskelet kapanisi yok"
t = t.replace(c, d, 1)

open(P, "w", encoding="utf-8").write(t)
print("2 newline eklendi (HOT_FUNC + src-iskelet)")
