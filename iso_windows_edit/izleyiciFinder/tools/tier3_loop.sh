#!/bin/bash
# ============================================================================
# tier3_loop.sh — İNDİR -> ANALİZ ET -> İŞLE otomatik sürücüsü (10 dk tıkı)
# Kullanıcı talimatı: "her 10 dk da bir githubdaki projeyi güncelle pushla"
#   + "indir -> analiz et -> işle mantığı döngüsünü kur bitene kadar devam et"
#
# Durum makinesi (idempotent — her tıkta güvenle çalışır):
#   1. Tarama çalışıyor mu? (pgrep) → sadece push, çık
#   2. Kuyrukta repo kaldı mı? → 8 dk'lık tarama dilimi (iz_tier3.py scan)
#   3. Kuyruk bitti + yeni bulgu var mı? → agg → iz_x8 → embed → make → GOD zinciri
#   4. Commit + push (önce fetch+rebase — depoda diğer oturumlar da çalışıyor)
# Ağaç yoksa (sandbox recycle): sparse re-clone ile kendini onarır.
# ============================================================================
set -u
MY=/home/z/my-project
TREE=$MY/iz/rcai
IZ=$TREE/iso_windows_edit/izleyiciFinder
SCRIPTS=$MY/scripts
LOG=$SCRIPTS/deep/tier3_loop.log
TOKF=$SCRIPTS/.ghtoken

log() { echo "[$(date '+%F %H:%M:%S')] $*" >> "$LOG"; }

# --- 0) ağaç var mı? yoksa onar ------------------------------------------------
if [ ! -d "$IZ/src" ]; then
  log "AĞAÇ YOK — sparse re-clone başlatılıyor"
  mkdir -p $MY/iz
  cd $MY/iz || exit 1
  TOK=$(cat "$TOKF" 2>/dev/null)
  git clone --filter=blob:none --sparse --depth 100 \
    "https://x-access-token:${TOK}@github.com/0xByteDeveloper/REPO_COLLECTION_AI.git" rcai2 2>>"$LOG" \
    && rm -rf rcai && mv rcai2 rcai \
    && cd rcai && git sparse-checkout set iso_windows_edit/izleyiciFinder 2>>"$LOG" \
    && git remote set-url origin "https://x-access-token:${TOK}@github.com/0xByteDeveloper/REPO_COLLECTION_AI.git" \
    && git config user.email "izleyici@finder.local" && git config user.name "izleyiciFinder Bot" \
    && ln -sfn $TREE $MY/work/rcai 2>/dev/null
  log "re-clone tamam"
fi

# --- 1) tarama sürüyor mu? ------------------------------------------------------
if pgrep -f "iz_tier3.py scan" > /dev/null 2>&1; then
  log "tarama zaten sürüyor — sadece push"
  bash "$SCRIPTS/iz_push.sh"
  exit 0
fi

# --- 2) kuyruk durumu -----------------------------------------------------------
LEFT=$(cd $SCRIPTS && python3 iz_tier3.py status 2>/dev/null | grep -oE 'kalan: [0-9]+' | grep -oE '[0-9]+')
LEFT=${LEFT:-0}
log "kuyruk kalan: $LEFT"

if [ "$LEFT" -gt 0 ]; then
  log "tarama dilimi başlıyor (480s)"
  cd $SCRIPTS && timeout 540 python3 iz_tier3.py scan --budget=480 --workers=8 >> "$LOG" 2>&1
  log "tarama dilimi bitti"
fi

# --- 3) kuyruk bittiyse: merge -> rebuild -> GOD zinciri ------------------------
# .tier3_merged işaretleyicisi: merge+GOD başarılıysa yazılır; yoksa sonraki tık yeniden dener
DONE_MARK=$SCRIPTS/deep/.tier3_merged
LEFT2=$(cd $SCRIPTS && python3 iz_tier3.py status 2>/dev/null | grep -oE 'kalan: [0-9]+' | grep -oE '[0-9]+')
LEFT2=${LEFT2:-0}
if [ "$LEFT2" -le 0 ] && [ ! -f "$DONE_MARK" ]; then
  # MERGE KİLİDİ — cron tığıyla yarış önlenir (çift DB yazımı = bozulma)
  MLOCK=$SCRIPTS/deep/.merge_lock
  if pgrep -f "iz_deep.py agg|iz_x8.py|embed_db.py" > /dev/null 2>&1; then
    log "merge başka süreçte sürüyor — bu tık atlıyor"
  elif [ -f "$MLOCK" ] && [ $(( $(date +%s) - $(cat "$MLOCK" 2>/dev/null || echo 0) )) -lt 1800 ]; then
    log "merge kilidi taze (<30dk) — bu tık atlıyor"
  else
    date +%s > "$MLOCK"
    log "KUYRUK TAMAMLANDI — merge zinciri başlıyor (agg -> x8 -> embed -> make -> GOD)"
    cd $SCRIPTS && python3 iz_deep.py agg >> "$LOG" 2>&1 && log "agg OK"
    cd $SCRIPTS && python3 iz_x8.py >> "$LOG" 2>&1 && log "iz_x8 OK"
    cd "$IZ" && make embed >> "$LOG" 2>&1 && make -j4 >> "$LOG" 2>&1 && log "make OK"
    DEMO=$(./izleyici bul --demo 2>/dev/null | grep -oE '[0-9]+ kan emici' | head -1)
    TEMIZ=$(./izleyici bul --temiz 2>/dev/null | grep -oE '[0-9]+ kan emici' | head -1)
    log "GOD zincir: demo=$DEMO temiz=$TEMIZ"
    # dogrula GOD-SİCİL doğrulaması --temiz ile yapılır (varsayılan=vanilla demo → her zaman exit 1)
    ./izleyici dogrula --temiz > /dev/null 2>&1 && { log "dogrula --temiz exit 0 — GOD"; touch "$DONE_MARK"; } || log "dogrula --temiz FAIL — işaretleyici YAZILMADI, sonraki tık yeniden dener"
    rm -f "$MLOCK"
  fi
fi

# --- 4) commit + push -----------------------------------------------------------
bash "$SCRIPTS/iz_push.sh"
log "tık tamamlandı"
