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
| `cible-poste` | `/var/log/lab/poste/agent.jsonl` | JSON Lines, un événement par ligne (voir ci-dessous) |

### Télémétrie de `cible-poste` (`agent.jsonl`)

Une ligne JSON par événement. Champs communs à tous : `type`, `timestamp_ms`
(epoch ms UTC), `host`.

- `new_process` : `pid`, `ppid`, `user`, `exe`, `cmdline`.
- `outbound_conn` : `pid`, `proc`, `dest_ip`, `dest_port`, `proto`.

Exemples et scénarios producteurs : `lab/bank/poste_default/README.md`. Ce
format est stable : la piste `auditd` a été écartée (incompatible avec
l'isolation des conteneurs du labo, voir `lab/bank/poste_default/README.md`),
l'agent par sondage reste la source et le format ne change pas.

## Vérité terrain

Les scénarios écrivent dans `lab/runs/<date>/ground-truth.jsonl` sur l'hôte
(format : `ground-truth.md`). Le SIEM le voit sous `/var/lib/siem/runs/`, en
lecture seule, et seul le scoreur le lit.
