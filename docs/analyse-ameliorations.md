# SIEM-Purple — État des fonctionnalités et pistes d'amélioration

> Rapport d'analyse (mis à jour novembre 2026). Il compare le SIEM-Purple aux
> SIEM professionnels, fait le point sur ce qui est implémenté, mesure la
> détectabilité des attaques, et liste les pistes restantes.

## 1. Ce que le SIEM-Purple fait aujourd'hui

Pipeline : **collecteurs → parsers → schéma d'événement commun → moteur de détection → stockage (SQLite) → scoreur → API REST/WebSocket → dashboard React**. Le tout tourne en conteneurs Docker, et la chaîne a été validée de bout en bout sur de vraies attaques du labo (voir §4).

| Brique | Ce qui est en place |
| --- | --- |
| **Collecte** | 5 collecteurs : agent JSONL, `auth.log`, `access.log` web, réseau (tcpdump), plus un lecteur de fichiers robuste (reprend après troncature / recréation de log). |
| **Normalisation** | Parsers auth, access web, tcpdump (SYN + données), agent JSON → un `event_t` commun (typage proche d'ECS). |
| **Détection** | Règles de seuil/fenêtre (brute force, port scan), **corrélation** (chaînes d'attaque), et **signatures chargées depuis des fichiers JSON** (`backend/rules/`). ~25 techniques couvertes (liste §3). Plus : **mapping MITRE ATT&CK**, **score de risque** par acteur, déduplication, détection « jamais vu avant », et **liste d'exceptions** (`suppress.json`) pour ne pas alerter sur un acteur de confiance. |
| **Stockage** | SQLite : events, alertes, lignes rejetées ; lecture + archivage (export JSONL puis purge). |
| **Scoreur** | Matrice de confusion (vrais positifs / faux négatifs / faux positifs), temps de détection, et un **score de détectabilité pondéré** par technique et par identifiant MITRE (facteurs : identification, rapidité, profondeur, confiance, escalade). |
| **API** | REST (`/api/events`, `/api/alerts`, `/api/rejected`, `/api/score`) + WebSocket temps réel. |
| **Dashboard** | React : Vue d'ensemble, Alertes, Score, Chaînes, Timeline, Rejets ; mise à jour en direct. |
| **Labo** | Banc de cibles vulnérables (SSH, DVWA, bWAPP, Juice Shop, poste…), boîte attaquante, panneau de contrôle web, familles d'attaques et campagnes multi-étapes (chaînes). |

## 2. Ce que font les SIEM professionnels (benchmark)

| Capacité | Splunk / Elastic / Wazuh / Sentinel / QRadar |
| --- | --- |
| Ingestion multi-sources | Pare-feu, endpoints, cloud, OS, via agents, API, syslog. |
| Normalisation | Schéma commun (CIM, ECS). |
| Corrélation temps réel | Relier des événements de plusieurs sources en un incident. |
| UEBA | Apprendre le comportement normal et flaguer les écarts ; score de risque. |
| Threat intelligence | Croiser avec des IP/domaines/hash/CVE malveillants connus. |
| Enrichissement | Géolocalisation, base d'actifs, annuaire. |
| MITRE ATT&CK | Rattacher chaque détection à une technique. |
| Alerting + SOAR | Priorisation et réponse automatisée. |
| Dashboards + conformité | Vues temps réel, rapports PCI/HIPAA. |
| Rétention + case management | Archivage à niveaux, gestion d'incidents. |

## 3. De l'analyse à l'implémentation

Les écarts repérés face aux SIEM pros ont été en grande partie comblés :

| Point analysé | État |
| --- | --- |
| Câblage des sources auth / réseau / web | ✅ Fait (collecteurs + parsers auth, access, tcpdump). La chaîne détecte sur de vraies attaques, pas seulement sur des tests. |
| Couverture de détection | ✅ Élargie à ~25 techniques : `ssh_bruteforce`, `ssh_root_bruteforce`, `ssh_user_enum`, `port_scan`, `service_version_scan`, `attack_chain`, `dir_enum`, `web_scan`, `xss_reflected`, `xss_stored`, `path_traversal`, `lfi`, `ssti`, `open_redirect`, `git_dump`, `backup_hunt`, `sql_injection`, `sqli_login`, `sqli_union`, `cmd_injection`, `idor_enum`, `file_upload_webshell`, `xxe`, `http_login_bruteforce`, `default_login`. |
| Mapping MITRE ATT&CK | ✅ Fait (les alertes et le score portent un identifiant MITRE). |
| Scoring plus riche | ✅ Score de risque + détectabilité pondérée par technique/MITRE. |
| Règles en données (pas en dur) | ✅ Signatures chargées depuis des fichiers JSON, modifiables sans recompiler. |

## 4. Détectabilité : le cœur purple team

Le principe : on confronte ce que le SIEM a détecté à ce que l'attaquant a réellement fait (vérité terrain), et on note la **furtivité** de chaque technique (de « Invisible / Discrète » à « Grillée »).

**Validé en démo** : une campagne « Intrusion SSH » (scan de ports → scan de versions → énumération d'utilisateurs → brute force) a déclenché toutes les détections attendues **et** la corrélation `attack_chain` (le SIEM a relié les étapes d'une même IP en une seule campagne). Score : 1 vrai positif, 0 faux négatif, détection en ~200 ms, détectabilité **89 « Grillée »** — autrement dit une attaque très bruyante, impossible à rater.

**Où une attaque peut encore passer sous le radar** (seuils fixes = contournables) :

| Règle | Seuil | Contournement | Durcissement possible |
| --- | --- | --- | --- |
| Brute force | 5 échecs / 30 s par IP | « low and slow » (4 essais / 30 s) ; attaque distribuée sur plusieurs IP | Fenêtre longue + seuil bas ; agréger par sous-réseau / ASN |
| Port scan | 10 ports distincts / 10 s par IP | Scan lent ; scan distribué | Détecter le scan lent ; corréler plusieurs IP vers une même cible |
| Corrélation | fenêtre de 2 min | Espacer les étapes au-delà de 2 min | Fenêtre adaptative, chaînage sur plus d'étapes |

C'est la boucle du projet : chaque trou mesuré est à la fois une faiblesse du SIEM à corriger (bleu) et une technique que le harness peut garder furtive (rouge).

## 5. Pistes restantes

- **Baseline comportementale (UEBA)** — apprendre le volume/pattern normal par acteur et flaguer les écarts (au-delà du score de risque actuel).
- **Enrichissement / threat intel** — réputation d'IP, géolocalisation, tag interne/externe.
- **Attaques distribuées** — agréger par sous-réseau pour attraper le brute force / scan réparti sur plusieurs IP.
- **Nuance de scoring** — une alerte de risque cumulé (`risk_incident`) sans action correspondante compte en faux positif ; à décider si c'est le comportement voulu.

## Sources

- [Splunk — 15 Must-Have SIEM Features](https://www.splunk.com/en_us/blog/learn/siem-features.html)
- [The CTO Club — 10 Essential SIEM Features](https://thectoclub.com/it-governance/siem-features/)
- [Securonix — 5 Essential SIEM Capabilities](https://www.securonix.com/blog/siem-guide-for-security-teams-5-essential-siem-capabilities/)
- [NetWitness — Mapping SIEM Capabilities to MITRE ATT&CK](https://www.netwitness.com/blog/siem-capabilities-to-mitre-attck/)
