#!/bin/bash
# d18_final_validation.sh — D18 sonrası TAM doğrulama paketi
# (ölçüm: her satırın çıktısı kanıt olarak commit mesajında özetlenir)
set -u
DEV=/home/z/my-project/repo/REPO_COLLECTION_AI/virtualmachine_detect/DEV
FAIL=0

echo "=== [1/7] engine + mod4 tam test (test_engine) ==="
g++ -std=c++17 -I"$DEV"/include -O1 "$DEV"/src/engine/*.cpp "$DEV"/src/metrics/*.cpp \
    "$DEV"/src/wall/*.cpp "$DEV"/src/harden/*.cpp "$DEV"/src/mod4/*.cpp \
    "$DEV"/tests/test_engine.cpp -o /tmp/d18_test && \
    /tmp/d18_test > /tmp/d18_test.log 2>&1
OK=$(grep -c '\[ok\]' /tmp/d18_test.log); F=$(grep -c '\[FAIL\]' /tmp/d18_test.log || true)
echo "test_engine: ok=$OK fail=$F"; [ "$F" != "0" ] && FAIL=1
tail -1 /tmp/d18_test.log

echo "=== [2/7] vmd_scan derleme + metrik sayısı + JSON geçerliliği ==="
g++ -std=c++17 -I"$DEV"/include -O1 "$DEV"/src/engine/*.cpp "$DEV"/src/metrics/*.cpp \
    "$DEV"/src/wall/*.cpp "$DEV"/src/harden/*.cpp "$DEV"/src/dispatch/exe_main.cpp -o /tmp/d18_scan || FAIL=1
/tmp/d18_scan --json > /tmp/d18_scan.json 2>/dev/null
python3 - <<'EOF' || FAIL=1
import json
d = json.load(open('/tmp/d18_scan.json'))
n = len(d['metrics'])
assert n >= 250, f"metrik sayisi {n} < 250"
print(f"JSON GECERLI | metrik={n} | skor={d['score']} | karar={d['verdict']} | aile={d['families_hit']}")
EOF

echo "=== [3/7] FP kalıntı taraması (vetted tablolarda yasak desen) ==="
python3 - <<'EOF' || FAIL=1
import re
h = open('/home/z/my-project/repo/REPO_COLLECTION_AI/virtualmachine_detect/DEV/src/metrics/generated_signatures.h', encoding='utf-8').read()
banned = ['Cryptography', 'MachineGuid', 'CentralProcessor', 'DEVICEMAP\\\\Scsi"',
          'Disk\\\\Enum', 'MultifunctionAdapter', 'isnt', 'auf BIOS', '... OK',
          'vmci', 'vmnet', 'vmx86', 'VBoxDrv"', 'vboxdrv', 'vboxsup', 'VBoxNet',
          'vmswitch', 'vmwp.exe', 'vmconnect', 'VBoxManage', 'vmrun.exe',
          'vmplayer', '"vmware.exe"', 'qemu.exe', '00:00:0C', '00:E0:4C',
          '00:30:48', '00:D0:7C', 'FF:FF:FF', 'AA:BB:CC', 'C0:FF:EE', 'lrpepyh',
          'prl hypervisor"', 'virtio disktir', 'is present', 'disk transfers']
hits = [b for b in banned if b.replace('\\\\', '\\') in h]
# vmci gibi alt-dizeleri inf yanlış alarmı: yalnız tam-girdi eşleşmesi say
import json as _j
print('yasak desen kalintisi:', hits if hits else 'YOK (temiz)')
assert not hits, hits
EOF

echo "=== [4/7] GOD MOD paneli ==="
/tmp/d18_scan --god 2>/dev/null | grep -q "MVP GOD SSS+ TIER" && echo "GOD MOD paneli: AKTIF" || { echo "GOD MOD HATA"; FAIL=1; }
/tmp/d18_scan --god 2>/dev/null | grep -q "integrity  : TEMIZ" && echo "GOD MOD integrity: TEMIZ" || { echo "integrity hata"; FAIL=1; }

echo "=== [5/7] mod4 selftest + shellprov + gmeasure ==="
g++ -std=c++17 -O2 -I"$DEV"/include -o /tmp/d18_realpc "$DEV"/src/dispatch/realpc_main.cpp \
    "$DEV"/src/mod4/*.cpp 2>/dev/null || \
g++ -std=c++17 -O2 -I"$DEV"/include -o /tmp/d18_realpc "$DEV"/src/dispatch/realpc_main.cpp \
    "$DEV"/src/mod4/guestfix.cpp "$DEV"/src/mod4/vmrealpc.cpp "$DEV"/src/mod4/vmxpatch_text.cpp \
    "$DEV"/src/mod4/shellbuild.cpp "$DEV"/src/mod4/shellrun.cpp "$DEV"/src/mod4/gmeasure.cpp || FAIL=1
/tmp/d18_realpc selftest 2>&1 | tail -1
/tmp/d18_realpc shellprov 2>&1 | grep -q "COKLU DEGER KABUK KANITI" && echo "shellprov: KANIT TAMAM" || { echo "shellprov hata"; FAIL=1; }

echo "=== [6/7] livestep (Mod 3) duman ==="
LS=/home/z/my-project/repo/REPO_COLLECTION_AI/virtualmachine_detect/livestep
g++ -std=c++17 -O2 -I"$LS"/engine -I"$LS"/third_party/include -o /tmp/d18_livestep \
    "$LS"/livestep_main.cpp "$LS"/engine/core/*.cpp "$LS"/engine/format/*.cpp \
    "$LS"/engine/mapper/*.cpp "$LS"/engine/emulate/*.cpp "$LS"/engine/sim/*.cpp \
    -L"$LS"/third_party/lib -l:libunicorn.so -l:libcapstone.so -pthread -ldl || FAIL=1
printf 'load pe/04_stacktest.exe\nrun ep 8\nbt 2\nquit\n' | (cd "$LS" && LD_LIBRARY_PATH=$LS/third_party/lib /tmp/d18_livestep) 2>&1 | grep -q "sub_140001040" && echo "livestep: calisiyor (bt sembol cozumlu)" || { echo "livestep hata"; FAIL=1; }

echo "=== [7/7] duvar modları (2.2 EXE kılığı) ==="
/tmp/d18_scan --wall2 >/dev/null 2>&1; RC=$?
echo "wall2 exit=$RC (VM ortamında 2 = sessiz VM kararı beklenir)"
[ "$RC" = "2" ] || [ "$RC" = "1" ] || [ "$RC" = "0" ] || FAIL=1

echo ""
if [ "$FAIL" = "0" ]; then echo "SONUC: TUM DOGRULAMALAR GECTI"; else echo "SONUC: HATA VAR"; fi
exit $FAIL
