#!/bin/bash
# ============================================================================
# maraton.sh — GOD SSS TIER 10-SAAT MARATON SÜRÜCÜSÜ
# Her part: 5000 repo İNDİR -> HER SATIRI tara -> agg -> merge -> embed -> make -> test
# Kuyruk bitene VEYA 10 saat (36.000 sn) dolana kadar kesintisiz çalışır.
# Her part kendi ProcessPool'unu kurar; kırılırsa state.json'dan devam edilir.
# ============================================================================
cd /home/z/my-project/scripts || exit 1

END=$(( $(date +%s) + 36000 ))   # 10 saat sınırı (kullanıcı talimatı)
W=${MARATON_WORKERS:-8}          # paralel işçi (kalibrasyon: 8 ~ maks verim)
LOGD=deep

# part numarası: mevcut log sayısından devam
P=$( ls $LOGD 2>/dev/null | grep -c '^maraton_part' ); P=$((P+1))

kalan() {
python3 - <<'EOF'
import json, os
if not os.path.exists('deep/queue.jsonl'):
    print(0); raise SystemExit
q=[json.loads(l) for l in open('deep/queue.jsonl', encoding='utf-8') if l.strip()]
done=set()
if os.path.exists('deep/done.txt'):
    done={l.strip() for l in open('deep/done.txt', encoding='utf-8') if l.strip()}
if os.path.exists('deep/state.json'):
    st=json.load(open('deep/state.json', encoding='utf-8'))
    done|=set(st.get('repos_done',[]))|set(st.get('repos_failed',[]))
left=sum(1 for r in q if r['repo'] not in done)
print(left)
EOF
}

echo "MARATON BAŞLADI $(date '+%F %H:%M:%S') · süre sınırı 10h · işçi $W"
while : ; do
  # 10 saat doldu mu?
  NOW=$(date +%s)
  [ $NOW -ge $END ] && { echo "SÜRE DOLDU (10h) — $(date '+%F %H:%M:%S')"; break; }

  LEFT=$(kalan)
  if [ "$LEFT" -le 0 ] 2>/dev/null; then
    echo "KUYRUK TAMAMLANDI — $(date '+%F %H:%M:%S')"
    break
  fi

  # bu part için kalan süreden küçük timeout (son part yarım kalmasın diye 90sn pay)
  TBUDGET=$(( END - NOW - 90 ))
  [ $TBUDGET -gt 5400 ] && TBUDGET=5400
  [ $TBUDGET -lt 300 ] && { echo "Kalan süre part için yetersiz"; break; }

  echo "=== PART $P · kalan kuyruk $LEFT · timeout ${TBUDGET}s · $(date '+%H:%M:%S') ==="
  timeout -s TERM $TBUDGET python3 iz_deep.py part -n 5000 -w $W \
      >> "$LOGD/maraton_part$P.log" 2>&1
  RC=$?
  echo "    part $P bitti rc=$RC · $(date '+%H:%M:%S') · $(grep -c '' $LOGD/maraton_part$P.log) satır log"
  P=$((P+1))
  sleep 3
done

# bitiş özeti
echo "=== MARATON BİTTİ $(date '+%F %H:%M:%S') ==="
python3 iz_deep.py status 2>/dev/null | head -6
echo "MARATON_DRIVER_EXIT"
