# Labo de test

Faute de harness offensif, le labo fournit des cibles et des scénarios
d'attaque scriptés pour alimenter et évaluer le SIEM.

## Cibles prévues (Docker Compose, réseau isolé)

| Service | Rôle | Télémétrie |
|---|---|---|
| `cible-ssh` | Serveur Linux avec sshd | `auth.log` |
| `cible-web` | Serveur web (nginx) | logs d'accès |
| `cible-poste` | Poste Linux « utilisateur » | processus, connexions sortantes |
| `attaquant` | Machine d'où partent les scénarios | aucune (n'est pas observée) |

Les logs des cibles sont exposés au SIEM par un volume partagé, et le réseau du
labo est visible par libpcap. Noms et chemins : voir `contracts/lab.md`.

## Scénarios

Un script par technique dans `scenarios/` (balayage de ports, brute force SSH,
scan web, etc.). Chaque exécution lance l'attaque depuis `attaquant` et écrit
la vérité terrain dans `runs/<date>/ground-truth.jsonl` (ignoré par git).
