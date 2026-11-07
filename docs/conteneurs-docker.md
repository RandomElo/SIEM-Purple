# Conteneurs Docker

Tout tourne dans Docker. Il y a deux `docker-compose.yml` : celui de la racine
(le SIEM et ses outils) et celui du labo (`lab/docker-compose.yml`, les cibles
et l'attaquant). Les deux partagent un réseau et un volume de logs, créés une
fois par `make lab-shared`. Détail du branchement : [`contracts/lab.md`](../contracts/lab.md).

## Côté SIEM (`docker-compose.yml` racine)

| Service | Rôle | Démarré par |
|---|---|---|
| `dev` | Chaîne de build : compilateur, CMake, Unity, clang-format, clang-tidy, ASan/UBSan. Profil `tools`, ne tourne que le temps d'une commande. En `seccomp=unconfined` pour que `make test` puisse lancer les tests sous `setarch -R` (sans ASLR : l'ASan de GCC 12 plante au hasard avec l'entropie ASLR des noyaux récents). | `make build` / `test` / `lint` / `shell` |
| `siem` | Le SIEM lui-même (détection). Expose l'API sur `127.0.0.1:8080` (machine hôte seulement, l'API n'a pas d'authentification), lit les logs des cibles et des capteurs réseau en lecture seule, et la vérité terrain des runs. | `make up`, `./start.sh` |
| `frontend` | Serveur de dev Vite du dashboard sur `5173`. Avec `VITE_USE_MOCKS=true`, tourne sur des données factices sans le backend. | `make up` |

Volumes et réseau :

| Nom | Rôle |
|---|---|
| `siem-data` (`/var/lib/siem`) | Données du SIEM (base, état). |
| `lab-logs` → `siem-purple-lab-logs` | Logs des cibles et des capteurs réseau, montés en lecture seule sous `/var/log/lab/`. Partagé avec le labo, `external`. |

## Côté labo (`lab/docker-compose.yml`)

| Service | Rôle |
|---|---|
| `cible-ssh` | Cible SSH (sshd mal configuré). Image choisie par `SSH_BANK_DIR`, défaut `bank/ssh_weak_password`. |
| `capteur-ssh` | Capteur réseau de `cible-ssh` (`lab/sensor/`) : partage son réseau (`network_mode: service:cible-ssh`), journalise les SYN reçus. |
| `cible-web` | Cible web (nginx ou image vulnérable). Image choisie par `WEB_BANK_DIR`, défaut `bank/web_dir_listing`. |
| `capteur-web` | Capteur réseau de `cible-web`, même principe que `capteur-ssh`. |
| `cible-poste` | Poste Linux observé par l'agent hôte (`bank/poste_default`), télémétrie `new_process` / `outbound_conn`. |
| `attaquant` | Boîte d'attaque (nmap, hydra, curl…) qui lance les scénarios et écoute les connexions retour. |

Toutes les cibles écrivent dans le volume `logs` (`siem-purple-lab-logs`), que le
SIEM relit. Toutes sont sur le réseau `siem-purple-lab`, sans accès extérieur.
Une cible se déploie à la carte avec `./lab/bin/deploy.sh <machine>` (la banque
complète est dans [`lab/README.md`](../lab/README.md)).

## Comment ça se branche

1. `make lab-shared` crée le réseau `siem-purple-lab` et le volume
   `siem-purple-lab-logs` (déclarés `external` des deux côtés).
2. Les cibles du labo écrivent leurs logs dans le volume ; le SIEM le monte en
   lecture seule sous `/var/log/lab/` et rejoint le réseau pour la capture.
3. `./start.sh` à la racine fait tout en une fois : réseau et volume partagés,
   backend SIEM, puis labo (attaquant + page de contrôle sur
   `http://127.0.0.1:8090`).
