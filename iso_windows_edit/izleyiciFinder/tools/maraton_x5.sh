#!/bin/bash
# ============================================================================
# maraton_x5.sh — GOD SSS TIER x5 MARATON SÜRÜCÜSÜ (Vn+Vn+1 çift vardiya)
# Her part: 5000 repo İNDİR -> HER SATIRI tara (x5 motoru: +WMI +başlangıç
# +adli depo) -> agg -> merge -> (her 3. partta) embed + derle + demo test.
# Kuyruk bitene VEYA 10 saat (36.000 sn) dolana kadar kesintisiz çalışır.
# Sandbox geri dönüştürülürse: cron tetikleyicisi bu sürücüyü yeniden başlatır.
# ============================================================================
cd /home/z/my-project/scripts || exit 1

END=$(( $(date +%s) + 36000 ))   # 10 saat sınırı (kullanıcı talimatı)
W=${MARATON_WORKERS:-8}          # paralel işçi (kalibrasyon: 8 ~ maks verim)
LOGD=deep

# part numarası: x5 log sayısından devam
P=$( ls $LOGD 2>/dev/null | grep -c '^maraton_x5_part' ); P=$((P+1))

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

echo "MARATON x5 BAŞLADI $(date '+%F %H:%M:%S') · süre sınırı 10h · işçi $W · motor x5"
while : ; do
  NOW=$(date +%s)
  [ $NOW -ge $END ] && { echo "SÜRE DOLDU (10h) — $(date '+%F %H:%M:%S')"; break; }

  LEFT=$(kalan)
  if [ "$LEFT" -le 0 ] 2>/dev/null; then
    echo "KUYRUK TAMAMLANDI — $(date '+%F %H:%M:%S')"
    break
  fi

  TBUDGET=$(( END - NOW - 90 ))
  [ $TBUDGET -gt 5400 ] && TBUDGET=5400
  [ $TBUDGET -lt 300 ] && { echo "Kalan süre part için yetersiz"; break; }

  # her 3. partta tam zincir (embed+derle+demo), aradakiler tarama+merge
  if [ $(( P % 3 )) -eq 0 ]; then
    MODE=""
  else
    MODE="--skip-build-flag"
  fi

  echo "=== PART $P · kalan kuyruk $LEFT · timeout ${TBUDGET}s · build=$([ -z "$MODE" ] && echo VAR || echo YOK) · $(date '+%H:%M:%S') ==="
  if [ -n "$MODE" ]; then
    # skip-build: tarama + agg + merge (ayrı süreçler — ProcessPool pickle güvenli)
    timeout -s TERM $TBUDGET bash -c \
      "python3 iz_deep.py run -n 5000 -w $W && python3 iz_deep.py agg && python3 iz_deep.py merge" \
      >> "$LOGD/maraton_x5_part$P.log" 2>&1
  else
    timeout -s TERM $TBUDGET python3 iz_deep.py part -n 5000 -w $W \
        >> "$LOGD/maraton_x5_part$P.log" 2>&1
  fi
  RC=$?
  echo "    part $P bitti rc=$RC · $(date '+%F %H:%M:%S') · $(grep -c '' $LOGD/maraton_x5_part$P.log) satır log"
  P=$((P+1))
  sleep 3
done

# bitiş özeti
echo "=== MARATON x5 BİTTİ $(date '+%F %H:%M:%S') ==="
python3 iz_deep.py status 2>/dev/null | head -8
echo "MARATON_DRIVER_EXIT"
