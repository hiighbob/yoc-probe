# Rapport d'audit — Phase 2 (verdict final)

Box TV onn/YOC — Amlogic S905Y4, kernel 5.15.196 (android14-5.15 GKI), build 16202347, patch 2026-09-01.

## 1. Contexte

La Phase 1 a documenté la vulnérabilité CVE-2026-43366 (io_uring) sur l'appareil. La Phase 2 élargit la recherche aux failles publiques affectant la branche 5.15.196, dans un cadre strictement défensif. Aucune exploitation n'est réalisée ni documentée.

## 2. Verdict final par faille

| CVE | Nature | Verdict final | Fondement |
|---|---|---|---|
| CVE-2026-43499 (GhostLock) | UAF futex PI requeue (remove_waiter) | **NON APPLICABLE** — chemin requeue PI désactivé dans le kernel | Sonde de contrôle : Seccomp=0, FUTEX_REQUEUE(non-PI)=0, FUTEX_CMP_REQUEUE_PI=ENOSYS ; correspond au code kernel `if (!IS_ENABLED(CONFIG_FUTEX_PI) && requeue_pi) return -ENOSYS` (kernel/futex/requeue.c). Refus au niveau syscall, tous contextes confondus. |
| CVE-2026-43366 | UAF io_uring | **APPLICABLE** (confirmé Phase 1) | Sondes Phase 1 ; exposition défensive principale |
| CVE-2026-64364 | OOB HID multitouch | Impraticable | Nécessite périphérique HID malveillant appairé |
| CVE-2026-53381 | UAF virtiofs | Non applicable | virtiofs absent |
| CVE-2026-99362 | Serveur NFS kernel | Non applicable | knfsd absent |
| CVE-2026-31629 | EoP kernel via NFC | Non applicable | Pas de contrôleur NFC |

## 3. Historique de la conclusion GhostLock (traçabilité)

- Conclusion initiale : « chemin bloqué par seccomp » — hypothèse non étayée.
- Révision 1 : cause du ENOSYS déclarée indéterminée après auto-vérification ; le filtrage seccomp était jugé improbable (advisory CIQ).
- Verdict final : le diagnostic de contrôle (Seccomp=0, requeue non-PI fonctionnel, requeue PI refusé) établit que le refus provient du kernel lui-même : la configuration de compilation exclut le chemin requeue PI (branche « PI not supported » de futex_requeue, documentée dans le code source android14 GKI). Le refus s'applique à tous les contextes d'exécution.
- Note historique : le chemin futex requeue PI est la surface d'attaque de Towelroot (CVE-2014-3153) ; sa désactivation dans ce kernel constitue un durcissement hérité de cette époque, qui neutralise incidemment GhostLock (CVE-2026-43499).

## 4. Limites

- La sonde ne déclenche aucune condition de vulnérabilité ; le verdict repose sur le refus du syscall, pas sur une démonstration d'exploitabilité.
- Seul le contexte Termux a été testé ; le verdict « non applicable » s'appuie sur le caractère kernel-wide du refus (absence de seccomp, refus syscall).
- Le kernel a été sollicité par 20 itérations de sonde io_uring en Phase 1 ; un redémarrage est recommandé.

## 5. Recommandations défensives

- Redémarrer normalement la box après les sondes (purge des workers io-wq bloqués).
- Désactiver le débogage réseau adb (port 5555) tant que le firmware n'est pas corrigé — l'exposition confirmée reste CVE-2026-43366 (io_uring).
- Surveiller l'arrivée du correctif (kernel > 5.15.196 couvrant CVE-2026-43366) via les mises à jour Walmart/Google.
- Envisager le signalement responsable des constats au programme Android Security.
- Privilégier les voies officielles de déverrouillage (fastboot flashing unlock via bouton reset) plutôt que toute exploitation kernel.

## 6. Sources

- Code source kernel Android GKI — kernel/futex/requeue.c : branche « PI not supported » (return -ENOSYS si CONFIG_FUTEX_PI absent), android.googlesource.com.
- man7.org — FUTEX_WAIT_REQUEUE_PI(2const) : ENOSYS = « opération non disponible à l'exécution ».
- nebusec.ai — « IonStack Part II: GhostLock » (2026-07-07) ; honeynet.org.mx ; labs.cloudsecurityalliance.org.
- CIQ Security Advisory — Mitigating GhostLock (2026-07-08) ; hack.ec (2026-10-27) ; kitploit (2026-08-21).
- kernel-internals.org — Towelroot (CVE-2014-3153), même surface d'attaque futex requeue PI.
- NVD / NIST — CVE-2026-64364 ; CVE-Vulnerability-Lookup — CVE-2026-53381 ; heise online — CVE-2026-99362 ; Android Security Bulletin — septembre 2026.
