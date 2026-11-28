#!/data/data/com.termux/files/usr/bin/bash
# ============================================================
# sonde_futex_pi_v2.sh — Audit Phase 2 (défensif)
# Vérification NON INVASIVE du chemin futex PI (CVE-2026-43499).
# Opérations futex normales uniquement — aucune exploitation.
# Usage : bash sonde_futex_pi_v2.sh [chemin_vers_boot.img]
# ============================================================
set -u
LOG="$HOME/sonde_futex_pi_resultats.txt"
: > "$LOG"
log(){ echo "$1" | tee -a "$LOG"; }

log "=== Sonde audit Phase 2 — futex PI (CVE-2026-43499) ==="
log "[*] Date : $(date)"
log "[*] Kernel : $(uname -r) ($(uname -m))"

BOOT="${1:-}"
if [ -n "$BOOT" ] && [ -f "$BOOT" ]; then
  log "[*] Analyse symboles dans $BOOT :"
  for sym in remove_waiter rt_mutex_start_proxy_lock futex_requeue \
             futex_wait_requeue_pi attach_pi_state; do
    if strings "$BOOT" 2>/dev/null | grep -qw "$sym"; then
      log "    [PRÉSENT]  $sym"
    else
      log "    [absent]   $sym"
    fi
  done
else
  log "[*] boot.img non fourni — étape symboles ignorée"
fi

log "[*] Test de joignabilité futex PI (opérations normales) :"
python3 - "$LOG" <<'PYEOF'
import ctypes, sys, threading, time, errno

LOG = sys.argv[1]
def log(msg):
    print(msg, flush=True)
    with open(LOG, 'a') as f:
        f.write(msg + '\n')

libc = ctypes.CDLL(None, use_errno=True)
SYS_futex = 98
FUTEX_LOCK_PI, FUTEX_UNLOCK_PI = 6, 7
FUTEX_WAIT_REQUEUE_PI, FUTEX_CMP_REQUEUE_PI, FUTEX_WAKE = 11, 14, 1

def futex(uaddr, op, val, val2=0, uaddr2=None, val3=0):
    r = libc.syscall(ctypes.c_long(SYS_futex),
                     ctypes.c_void_p(uaddr), ctypes.c_long(op),
                     ctypes.c_uint(val), ctypes.c_uint(val2),
                     ctypes.c_void_p(uaddr2 or 0), ctypes.c_uint(val3))
    return r if r >= 0 else -ctypes.get_errno()

u1 = ctypes.c_int(0); u2 = ctypes.c_int(0)
a1, a2 = ctypes.addressof(u1), ctypes.addressof(u2)
res = {}

def waiter():
    res['wait'] = futex(a1, FUTEX_WAIT_REQUEUE_PI, 0, 0, a2, 0)

r = futex(a1, FUTEX_LOCK_PI, 0)
if r == 0:
    log("    FUTEX_LOCK_PI           -> 0 (support PI actif)")
    futex(a1, FUTEX_UNLOCK_PI, 0)
else:
    e = -r
    log(f"    FUTEX_LOCK_PI           -> errno {errno.errorcode.get(e, e)}")

t = threading.Thread(target=waiter, daemon=True); t.start()
time.sleep(0.2)
r = futex(a1, FUTEX_CMP_REQUEUE_PI, 1, 1, a2, 0)
futex(a2, FUTEX_WAKE, 1); t.join(timeout=2)
if r >= 0:
    log(f"    FUTEX_CMP_REQUEUE_PI    -> {r} (chemin requeue PI JOIGNABLE)")
else:
    e = -r
    log(f"    FUTEX_CMP_REQUEUE_PI    -> errno {errno.errorcode.get(e, e)}")
w = res.get('wait')
log(f"    FUTEX_WAIT_REQUEUE_PI   -> {w if w is not None else 'timeout/non terminé'}")

log("[*] CONCLUSION SONDE :")
log("    - Joignable = le chemin de code existe et répond aux appels normaux.")
log("    - Cela ne PRUVE PAS la vulnérabilité ; seule l'analyse du correctif")
log("      amont (kernel > 5.15.196) établit que ce chemin était défectueux.")
PYEOF

log "=== Fin de sonde — résultats affichés ci-dessus et dans $LOG ==="
