# Labo de test

Faute de harness offensif, le labo fournit des cibles et des scénarios
d'attaque scriptés pour alimenter et évaluer le SIEM. On déploie une machine
volontairement mal configurée depuis une banque, puis on lance une attaque
prédéfinie contre elle. Chaque attaque écrit sa vérité terrain, que le scoreur
lira ensuite.

Tout se passe sur un réseau Docker isolé (`internal`, sans accès Internet) et
n'utilise que des mots de passe factices.

Les points d'entrée exécutables sont regroupés dans `bin/` (`start.sh`,
`deploy.sh`, `ensure_shared.sh`, `run_scenario.py`, `run_chain.py`,
`machine_cli.py`) et les scripts de test dans `tests/` (`run_tests.sh`,
`integration_test.sh`). On les lance depuis la racine du labo, en préfixant par
le dossier (`./bin/start.sh`).

## Cibles prévues (Docker Compose, réseau isolé)

| Service | Rôle | Télémétrie |
|---|---|---|
| `cible-ssh` | Serveur Linux avec sshd | `auth.log` |
| `cible-web` | Serveur web (nginx) | logs d'accès |
| `cible-poste` | Poste Linux « utilisateur » observé par un agent | `poste/agent.jsonl` (processus, connexions sortantes) |
| `attaquant` | Machine d'où partent les scénarios | aucune (n'est pas observée) |

Les logs des cibles sont exposés au SIEM par un volume partagé. Pour les
sondages de ports, un capteur par cible exposée (`lab/sensor/`) partage son
réseau et écrit les SYN reçus dans ce même volume (voir « Capteurs réseau »,
`contracts/lab.md`) : le SIEM n'a pas besoin d'être sur le réseau du labo.
Noms et chemins : voir `contracts/lab.md`.

## Banque de machines

`bank/` contient une machine mal configurée par sous-dossier (manifeste
`machine.json` + `Dockerfile`, ou un champ `image` pour réutiliser une banque
existante comme DVWA ou OWASP Juice Shop). Le format et la liste sont dans
[`bank/README.md`](bank/README.md). Déployer une machine :

```
./bin/deploy.sh ssh_weak_password     # construit et lance la cible
./bin/machine_cli.py list             # voir la banque
```

## Scénarios

Une trentaine de techniques sont définies dans `lib/scenario.py`, réparties en
trois familles selon la télémétrie qu'elles produisent :

- SSH et réseau (`ssh_bruteforce`, `ssh_user_enum`, `port_scan`…) → `auth.log`,
  capture réseau ;
- web (`web_scan`, `dir_enum`, `api_enum`, `sqli_login`, `sql_injection`,
  `xss_reflected`, `lfi`, `cmd_injection`, `ssti`, `xxe`…) → `access.log` ;
- post-exploitation sur le poste (`host_recon`, `network_discovery`,
  `credential_access`, `privilege_escalation`, `suspicious_download`,
  `reverse_shell`, `lateral_movement`, `c2_beacon`, `data_exfil`,
  `defense_evasion`, `persistence_cron`) → `poste/agent.jsonl` (évènements
  `new_process` et `outbound_conn`).

La logique d'un scénario (commande à lancer, vérité terrain attendue, mesure de
la fenêtre de temps, machine où il s'exécute) est testée ; `bin/run_scenario.py`
n'y ajoute que l'I/O réelle (IP de l'acteur, lancement via `docker compose exec`).
Les attaques classiques partent de l'attaquant ; les scénarios de
post-exploitation s'exécutent sur le poste déjà compromis (`runs_on`), où un
agent les observe. La plupart des attaques web passent par une charge générique
`attacker/attacks/http_probe.sh <mode>` ; `dir_enum` fait exception et lance
gobuster (`attacker/attacks/dir_enum.sh`). Les scénarios post-ex passent par les
scripts `bank/poste_default/postex/`.

Les scans et brute forces s'appuient sur de vraies listes (`attacker/wordlists/`,
copiées dans l'image sous `/opt/wordlists/`) : `common.txt` pour l'énumération
de chemins, `passwords.txt` pour deviner les mots de passe SSH. Le but est une
télémétrie dense et réaliste, pas un geste symbolique. La vérité terrain part dans
`runs/<date>/ground-truth.jsonl` (ignoré par git). Détail de la télémétrie du
poste : [`bank/poste_default/README.md`](bank/poste_default/README.md).

```
python3 bin/run_scenario.py web_scan          # n'importe quelle technique du registre
python3 bin/run_scenario.py ssh_bruteforce
ATTEMPTS=50 python3 bin/run_scenario.py ssh_bruteforce
```

`scenarios/ssh_bruteforce.sh` et `scenarios/port_scan.sh` sont de simples
raccourcis d'exemple ; `bin/run_scenario.py <technique>` lance n'importe quel
scénario du registre.

### Chaînes d'attaque

Une chaîne enchaîne plusieurs scénarios en une seule campagne, pour produire une
vraie suite corrélée (reconnaissance → accès → post-exploitation → exfiltration)
plutôt que des actions isolées. Les chaînes sont définies dans `lib/chain.py`
(`ssh_breach`, `web_breach`, `poste_killchain`, `full_breach`) et lancées par
`bin/run_chain.py <chaîne>`. Chaque étape écrit sa propre ligne de vérité terrain
sous un même run (ids séquentiels, fenêtres de temps ordonnées) : le scoreur peut
alors les apparier comme une chaîne. Aucun changement du format de vérité terrain.

```
python3 bin/run_chain.py full_breach     # recon + accès SSH, puis post-ex du poste
```

## Page de contrôle

Pour piloter le labo depuis le navigateur plutôt qu'en ligne de commande :

```
./bin/start.sh                        # http://127.0.0.1:8090 (recommandé)
python3 control/server.py         # juste la page, sans (re)démarrer l'attaquant
```

La page a trois onglets. **Cibles** : on choisit d'abord une famille d'attaque
(Reconnaissance, Force brute, Injection web, Post-exploitation) ; la page
n'affiche ensuite que les cibles concernées, chacune en carte (vignette,
sévérité, pastille verte/rouge pour l'état de la VM), et un clic ouvre un modal
pour la déployer et lancer les attaques de cette famille. Les attaques y sont
présentées par leur nom français (l'id technique reste visible dessous), et
chaque badge de vulnérabilité affiche une infobulle d'explication au survol. Les
attaques réglables (brute force, balayage de ports) ont un champ pour choisir le
nombre de tentatives ou la plage de ports.
**Chaînes** : les chaînes d'attaque (voir ci-dessus), lançables d'un bouton.
Une chaîne pouvant durer plusieurs minutes, elle s'exécute en arrière-plan : le
bouton répond tout de suite et le déroulé se suit dans l'onglet Logs.
**Logs** : le journal du labo, un événement par carte horodatée (VM déployée,
attaque ou chaîne lancée, échecs), groupé par jour et rafraîchi tout seul. Le service ne
dépend que de la bibliothèque standard de
Python et tourne sur l'hôte, à côté de Docker, en écoutant sur localhost. Il
appelle `bin/deploy.sh` et les scénarios ; les noms sont validés contre la banque
et une liste blanche de scénarios avant toute exécution. C'est une page propre
au labo, volontairement séparée du dashboard du SIEM : l'attaquant et le juge
restent distincts.

## Déroulé complet

Une seule commande, qui crée le réseau et le volume partagés si besoin, démarre
l'attaquant et ouvre la page de contrôle :

```
./bin/start.sh                           # puis http://127.0.0.1:8090
```

En ligne de commande si tu préfères : `./bin/deploy.sh <machine>` puis
`python3 bin/run_scenario.py <technique>`. Le réseau et le volume sont créés automatiquement
(`ensure_shared.sh`, équivalent de `make lab-shared`), rien à lancer à la main.

## Tests

Deux niveaux, les deux obligatoires :

```
./tests/run_tests.sh          # tests unitaires, hors ligne (bibliothèque standard, Docker bouchonné)
./tests/integration_test.sh   # chaîne complète sur Docker réel : toutes les attaques + télémétrie
make lab-test                 # depuis la racine : les tests unitaires du labo en conteneur (CI)
```

**Règle : on teste tout, pour de vrai, pas seulement en bouchonné.** Après
toute modification d'une attaque, d'un payload, d'une cible ou du pipeline,
lancer `./tests/integration_test.sh` en plus de `./tests/run_tests.sh`, et tout doit passer.
Le test d'intégration déploie une vraie cible SSH et une vraie cible web, lance
chaque scénario du registre, et vérifie que chacun écrit sa vérité terrain et
que la télémétrie arrive bien (`auth.log`, `access.log`).

Les tests unitaires (Docker bouchonné) ne sont qu'un filet rapide : ils ne
construisent pas les images ni ne font tourner les conteneurs, donc ils ne
peuvent pas prouver que la chaîne marche. Une tâche n'est finie que quand le
test d'intégration réel est vert. Un assistant IA qui a accès à Docker sur la
machine lance lui-même ce test réel, il ne se contente jamais du bouchonné.

Le cœur du labo est en Python testé (`lib/`, `control/`) : chargement et
validation de la banque, écriture conforme de la vérité terrain, contexte de
run, orchestration des attaques (quelle commande, quelle vérité terrain, quelle
fenêtre de temps) et garde-fous de l'API de contrôle. Ce qui reste hors tests
est volontairement réduit à l'irréductible : l'appel réseau réel (sshpass,
nmap, gobuster) et la couche Docker (Dockerfiles, `docker-compose.yml`), qui se
vérifient en lançant le labo.
