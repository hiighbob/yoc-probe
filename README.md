# yoc-probe

Sondes de diagnostic pour box TV onn/YOC (Amlogic S905Y4, kernel 5.15.196, android14-5.15 GKI) — usage personnel, cadre défensif (audit), aucune exploitation.

## Contenu

- `p9.c` … `p17.c` : sondes io_uring (Phase 1) — investigation de CVE-2026-43366.
- `sonde_futex_pi_v2.sh` : sonde non invasive du chemin futex PI (Phase 2, CVE-2026-43499 / GhostLock).
- `sonde_futex_diag_v3.sh` : diagnostic de la cause du ENOSYS observé (Seccomp vs config kernel).
- `RAPPORT_PHASE2.md` : rapport d'audit Phase 2 — verdict final par faille, traçabilité des conclusions, limites et recommandations.

## Conclusions clés

- **CVE-2026-43366 (io_uring)** : applicable — exposition défensive principale (désactiver adb réseau, redémarrer la box).
- **CVE-2026-43499 (GhostLock, futex PI)** : non applicable — le chemin requeue PI est désactivé dans le kernel (`CONFIG_FUTEX_PI` absent → `ENOSYS` au niveau syscall, tous contextes). Durcissement hérité de l'époque Towelroot (CVE-2014-3153).

## Avertissement

Ces sondes utilisent uniquement des opérations système normales et bénignes. Elles ne prouvent pas d'exploitabilité et ne doivent pas être utilisées à des fins d'exploitation.
