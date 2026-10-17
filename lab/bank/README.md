# Banque de machines cibles

Chaque sous-dossier est une machine volontairement mal configurée, prête à être
déployée dans le labo. Tout est factice et réservé au réseau isolé du labo :
aucun secret réel, aucun mot de passe qui servirait ailleurs.

## Contenu d'une machine

Un dossier par machine (nom en `snake_case`), avec :

- `machine.json` : le manifeste (voir ci-dessous).
- soit un `Dockerfile` (cible construite localement), soit un champ `image`
  dans le manifeste (cible tirée d'une banque existante : DVWA, Juice Shop…).
  Le chargement échoue s'il n'y a ni l'un ni l'autre.

## Le manifeste `machine.json`

| Champ | Rôle |
|---|---|
| `name` | Nom `snake_case`, identique au dossier. |
| `service` | Rôle joué dans le labo : `cible-ssh`, `cible-web` ou `cible-poste` (voir `contracts/lab.md`). |
| `image` | Optionnel : image à tirer d'une banque existante. Sinon, un `Dockerfile` local est requis. |
| `source` | D'où vient la cible (ex. « OWASP Juice Shop »), affiché sur la carte. |
| `category` | `web` ou `ssh`, choisit la vignette de la carte. |
| `severity` | `critical`, `high`, `medium` ou `low`, pour le badge. |
| `summary` | Une phrase d'accroche affichée sur la carte. |
| `description` | Description plus complète. |
| `telemetry` | Chemins des logs écrits pour le SIEM, sous `/var/log/lab/`. |
| `telemetry_ready` | `true` si les logs arrivent déjà au SIEM ; `false` pour une image externe tant qu'un adaptateur de logs n'est pas branché. |
| `vulnerabilities` | Liste `{name, explains}` : chaque faille et son explication, affichées sur la carte. |
| `attacks` | Scénarios applicables (doivent exister dans `lib/scenario.py`). |
| `misconfigurations` | Les faiblesses volontaires. |
| `credentials` | Comptes de test (factices ou publics), chacun avec un `note`. |
| `listens` | Ports ouverts (`port`, `proto`). |
| `env` | Optionnel : variables d'environnement passées à l'image (ex. connexion à la base). |
| `database` | Optionnel : service compagnon à démarrer (`image` + `env`), pour une image qui en dépend (ex. DVNA → MySQL). |

Le manifeste est validé par `lib/machine_bank.py` : un `service` inconnu ou une
`telemetry` vide fait échouer le chargement.

## Machines fournies

| Machine | Service | Origine | Faiblesse principale |
|---|---|---|---|
| `ssh_weak_password` | `cible-ssh` | local | Auth par mot de passe + compte faible, sans limitation. |
| `ssh_root_login` | `cible-ssh` | local | Connexion root directe par mot de passe faible. |
| `web_dir_listing` | `cible-web` | local | nginx avec autoindex et `.git/` exposé. |
| `web_verbose_errors` | `cible-web` | local | nginx qui fuit sa version, un `.env` et des backups. |
| `web_dvwa` | `cible-web` | image DVWA | Injections SQL, XSS, upload. |
| `web_juice_shop` | `cible-web` | image OWASP Juice Shop | OWASP Top 10 (Node/Angular). |
| `web_webgoat` | `cible-web` | image OWASP WebGoat | Leçons guidées : injections, XXE, désérialisation. |
| `web_mutillidae` | `cible-web` | image OWASP Mutillidae II | Dizaines de failles PHP, niveau réglable. |
| `web_bwapp` | `cible-web` | image bWAPP | Une centaine de vulnérabilités web. |
| `web_dvna` | `cible-web` | image DVNA | OWASP Top 10 côté Node.js. |
| `poste_default` | `cible-poste` | local | Poste observé par un agent : télémétrie processus et connexions sortantes. |

Les noms d'images externes sont donnés tels quels ; vérifier le tag au premier
`docker pull`. Les six cibles web externes (`web_dvwa`, `web_juice_shop`,
`web_mutillidae`, `web_bwapp`, `web_webgoat`, `web_dvna`) sont
`telemetry_ready: true` : leurs logs arrivent au SIEM via l'adaptateur de logs
(voir plus bas).

`poste_default` est construit localement et observé par un agent hôte ; sa
télémétrie (`new_process`, `outbound_conn`) et ses scénarios de
post-exploitation sont décrits dans
[`poste_default/README.md`](poste_default/README.md).

## Adaptateur de logs des cibles web externes

Une image externe (DVWA, Juice Shop…) écrit ses logs dans son propre format et
à sa place, que le SIEM ne lit pas. `deploy.sh` la place donc derrière un
adaptateur : un reverse-proxy nginx (`adapter/`) qui répond en tant que
`cible-web`, relaie vers l'image réelle (placée sur un alias interne
`cible-web-upstream`, sur le port déclaré dans son manifeste) et écrit un
`access.log` au format `combined` dans le volume partagé `/var/log/lab/web/`,
exactement ce qu'attend le SIEM (`contracts/lab.md`). C'est transparent pour
l'attaquant et les scénarios, qui visent toujours `cible-web:80`.

Une image web ainsi vérifiée (logs bien reçus) passe à `telemetry_ready: true`.
C'est le cas des six cibles web externes.

Certaines images ont besoin d'un service compagnon pour démarrer (DVNA a besoin
de MySQL). Le manifeste le déclare : `database` (image et variables d'env du
compagnon, démarré sur l'alias `<service>-db`) et `env` (variables passées à
l'image, p. ex. `MYSQL_HOST`). `deploy.sh` lance le compagnon, attend qu'il
réponde, puis l'image et l'adaptateur. Identifiants de base factices, labo only.

## Ajouter une machine

1. Créer `bank/<nom>/machine.json` et `bank/<nom>/Dockerfile`.
2. `./tests/run_tests.sh` : le test de la banque valide le nouveau manifeste.
3. La machine apparaît dans `./bin/machine_cli.py list` et sur la page de contrôle.
