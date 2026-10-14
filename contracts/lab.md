# Labo ↔ SIEM (brouillon)

Ce que le labo fournit au SIEM, et où le SIEM le trouve.

## Réseau

Réseau Docker `siem-purple-lab`, créé par `make lab-shared` avec `--internal`
(aucun accès à Internet). Toutes les cibles et l'attaquant y sont branchés ;
le SIEM aussi, pour la capture libpcap.

## Logs des cibles

Volume Docker `siem-purple-lab-logs`, créé par `make lab-shared`. Les cibles y
écrivent, le SIEM le lit en lecture seule sous `/var/log/lab/` :

| Cible | Fichier vu par le SIEM | Format |
|---|---|---|
| `cible-ssh` | `/var/log/lab/ssh/auth.log` | syslog standard de sshd |
| `cible-web` | `/var/log/lab/web/access.log` | format `combined` de nginx |
| `cible-poste` | `/var/log/lab/poste/agent.jsonl` | à définir (processus, connexions) |

## Vérité terrain

Les scénarios écrivent dans `lab/runs/<date>/ground-truth.jsonl` sur l'hôte
(format : `ground-truth.md`). Le SIEM le voit sous `/var/lib/siem/runs/`, en
lecture seule, et seul le scoreur le lit.
