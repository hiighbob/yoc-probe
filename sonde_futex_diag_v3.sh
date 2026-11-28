#!/data/data/com.termux/files/usr/bin/bash
# sonde_futex_diag_v3.sh — diagnostic de la cause du ENOSYS (non invasif)
# Résultat attendu documenté dans RAPPORT_PHASE2.md
set -u
echo "=== Diagnostic ENOSYS futex requeue (audit Phase 2) ==="

echo "[*] Mode seccomp du processus courant :"
grep Seccomp /proc/self/status

echo "[*] Tests de contrôle (opérations futex normales) :"
python3 <<'PYEOF'
import ctypes, errno
libc = ctypes.CDLL(None, use_errno=True)
def fx(uaddr, op, val, val2=0, uaddr2=0, val3=0):
    r = libc.syscall(ctypes.c_long(98), ctypes.c_void_p(uaddr),
                     ctypes.c_long(op), ctypes.c_uint(val),
                     ctypes.c_uint(val2), ctypes.c_void_p(uaddr2),
                     ctypes.c_uint(val3))
    return r if r >= 0 else -ctypes.get_errno()

u = ctypes.c_int(0); a = ctypes.addressof(u)
r = fx(a, 5, 0, 1, a, 0)
print(f"    FUTEX_REQUEUE (non-PI)  -> {r if r >= 0 else 'errno ' + errno.errorcode.get(r, str(r))}")
r = fx(a, 14, 0, 1, a, 0)
print(f"    FUTEX_CMP_REQUEUE_PI    -> {r if r >= 0 else 'errno ' + errno.errorcode.get(-r, str(-r))}")
PYEOF
echo "=== Interprétation : ==="
echo "  - Seccomp=2 + REQUEUE(non-PI) OK + REQUEUE_PI ENOSYS -> filtre inspectant les op PI"
echo "  - Seccomp=0/1 + REQUEUE_PI ENOSYS -> cause kernel/config, PAS seccomp"
echo "  - Les deux ENOSYS -> blocage plus large du chemin requeue"
