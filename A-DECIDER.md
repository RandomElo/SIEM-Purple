# À décider en équipe

Tout ce qui doit être tranché à trois, de préférence pendant la phase 0, avant
de travailler chacun de son côté. La colonne « Proposition » reprend ce qui est
déjà en brouillon dans le dépôt : on peut la valider telle quelle ou la changer.
La colonne « Explication » précise l'enjeu des questions encore ouvertes.
Remplissez la colonne « Décision », puis reportez le choix dans le fichier
concerné.

## 1. Équipe et organisation

| # | Question | Proposition | Explication | Décision |
| --- | --- | --- | --- | --- |
| 1.1 | Qui prend chaque domaine (A. Ingestion, B. Cœur, C. Exposition) ? | À inscrire dans le tableau du README | A lit et normalise les logs (collecteurs, parsers). B stocke, détecte et calcule le score. C fait le programme principal, l'API et le dashboard React. Chaque domaine a un seul responsable, seul à modifier ses dossiers. | |
| 1.2 | Qui prend le labo, en plus de son domaine ? | Celui dont le domaine est le plus léger au début | | Eloi |
| 1.3 | Quel domaine pour la personne qui utilise Claude web ? | A (parsers) : fonctions pures, peu de fichiers par tâche | Claude dans le navigateur ne voit pas le dépôt et ne lance pas les tests : il faut lui coller les fichiers à la main. Un domaine où une tâche touche un ou deux fichiers sans dépendance (un parser prend une ligne, rend un événement) limite les copier-coller. | |
| 1.4 | Qui crée le dépôt GitHub, public ou privé ? | | Reste à dire s'il est public ou privé. Public : visible par tous, utile pour un portfolio, mais attention à ne jamais pousser de secret. Privé : visible seulement par l'équipe et les invités (le prof). | Eloi (dépôt déjà créé) |
| 1.5 | Licence | MIT (suggéré dans le README) | Sans licence, le code est « tous droits réservés » : personne d'autre n'a le droit de le réutiliser. MIT : chacun peut réutiliser, modifier, vendre, à condition de garder la mention de copyright ; la plus simple et la plus courante. Apache 2.0 : comme MIT, avec en plus une clause sur les brevets et l'obligation de signaler les fichiers modifiés. GPL v3 (copyleft) : réutilisation libre, mais tout logiciel dérivé distribué doit lui aussi être publié en GPL avec son code source. AGPL v3 : comme la GPL, et l'obligation s'applique même si le logiciel est seulement utilisé à travers le réseau (une API, un site). Pour un projet d'école, MIT suffit ; GPL si vous voulez empêcher qu'on le reprenne en code fermé. | |
| 1.6 | Où se suivent les tâches ? | GitHub Projects : À faire / En cours / Fini | | Un fichier de tâches dans chaque dossier (comme `lab/TODO.md`) |
| 1.7 | Où prévient-on d'un changement de contrat ? | Un canal dédié (Discord, groupe…) | | Discord |

## 2. Workflow et qualité

| # | Question | Proposition | Explication | Décision |
| --- | --- | --- | --- | --- |
| 2.1 | Ajouter une CI GitHub Actions (build, tests, lint à chaque push) ? | Oui, sans bloquer les push : elle signale seulement | | Oui, sans bloquer les push |
| 2.2 | Langue des commits | Français, préfixés par le module (`parsers: ...`) | | Français, préfixés par le module |
| 2.3 | Nomenclature des fichiers et fonctions | Celle de `CLAUDE.md` | | Celle de `CLAUDE.md` |
| 2.4 | Style C | `.clang-format` actuel (LLVM, indentation 4, 100 colonnes) | | `.clang-format` actuel |
| 2.5 | Règles clang-tidy | `.clang-tidy` actuel (analyzer, bugprone, performance, portability) | | `.clang-tidy` actuel |
| 2.6 | Bibliothèques externes : paquets Debian ou code copié dans le dépôt ? | cJSON par apt, mongoose copié (un seul fichier) | | Paquets Debian, code copié seulement si le paquet n'existe pas |
| 2.7 | Où ranger le code tiers copié, et qui en est responsable ? | `backend/third_party/`, fichier partagé | Le code tiers, c'est du code écrit par d'autres qu'on copie tel quel dans le dépôt parce qu'il n'existe pas en paquet Debian (probablement mongoose : `mongoose.c` et `mongoose.h`, le serveur HTTP/WebSocket de l'API). Il faut décider dans quel dossier le mettre, pour ne pas le mélanger à notre code (il est exclu du clang-format et du clang-tidy), et qui s'occupe de le mettre à jour en cas de faille. Comme plusieurs domaines peuvent en dépendre, la proposition en fait un fichier partagé : on n'y touche qu'à trois. | |

## 3. Schéma d'événement (`backend/include/siem/event.h`)

| # | Question | Proposition | Explication | Décision |
| --- | --- | --- | --- | --- |
| 3.1 | Format du timestamp. Le README dit « monotone », le brouillon utilise l'heure réelle | Epoch en millisecondes UTC (comparable à la vérité terrain) | | Epoch en millisecondes UTC (heure réelle) |
| 3.2 | Liste des sources | `auth`, `network`, `web`, `agent` | | Validée, extensible au besoin |
| 3.3 | Liste des types d'événements de départ | `auth_fail`, `auth_success`, `port_scan`, `new_process`, `outbound_conn`, `http_request` | | Validée, extensible au besoin |
| 3.4 | Qui fixe la sévérité d'un événement : le parser ou la détection ? | | | La détection |
| 3.5 | Champs texte : taille fixe ou allocation dynamique ? | Taille fixe (128 / 1024 octets), plus simple et sans fuite | | Taille fixe |
| 3.6 | `details` : chaîne JSON ou structure par source ? | Chaîne JSON (`details_json`) | | Chaîne JSON |
| 3.7 | Que fait un parser d'une ligne illisible ? | Il renvoie une erreur, la ligne est comptée et ignorée | | Il renvoie une erreur, et la ligne est quand même affichée dans l'interface |

## 4. Interfaces des modules (`backend/include/siem/*.h`)

| # | Question | Proposition | Explication | Décision |
| --- | --- | --- | --- | --- |
| 4.1 | Ingestion temps réel : un thread par source ou une boucle `epoll` ? | Un thread par source, plus simple à écrire | Le SIEM surveille plusieurs fichiers en direct (auth.log, logs nginx, télémétrie de l'agent). Un thread par fichier : facile à lire, mais les threads tournent en parallèle et il faut des verrous (voir 4.2). Une boucle `epoll` : un seul fil qui attend sur tous les fichiers à la fois, sans problème de concurrence, mais plus de code. | |
| 4.2 | Qui protège les accès concurrents (stockage, détection) ? | `main.c` (domaine C), avec un mutex | Si deux threads écrivent en même temps dans le stockage ou la détection, les données peuvent se corrompre. Un mutex (verrou) force à passer un par un. La question : chaque module se protège lui-même, ou `main.c`, qui les appelle, pose le verrou autour des appels. | |
| 4.3 | Comment choisir les collecteurs actifs et leurs chemins ? | Fichier de config ou variables d'environnement | Il faut dire au SIEM quelles sources lire et où sont les fichiers (par exemple `/var/log/auth.log`). Un fichier de config est plus lisible quand il y a beaucoup de réglages ; les variables d'environnement se règlent directement dans le `docker-compose.yml`. | |
| 4.4 | Règles de détection : codées en C ou décrites dans un fichier de config ? | En C au début, fichier plus tard | En C : une fonction par règle, rapide et facile à tester, mais changer un seuil demande de recompiler. Dans un fichier (YAML, à la manière de Sigma) : modifiable sans recompiler, mais il faut écrire et tester le lecteur de ce fichier. | |
| 4.5 | Seuils des règles (N événements en T secondes) | À fixer règle par règle, dans les tests | Une règle se déclenche après N événements en T secondes (par exemple 5 échecs SSH en 60 s). Trop bas : faux positifs ; trop haut : attaques ratées. La proposition est de les choisir au cas par cas, en écrivant le test de la règle. | |
| 4.6 | Que veut dire `confidence` dans une alerte, comment la calculer ? | | Champ de l'alerte qui dit à quel point la détection est sûre (par exemple de 0 à 1). Options : une valeur fixe par règle, un calcul (plus il y a d'événements, plus c'est sûr), ou supprimer le champ s'il ne sert à rien au dashboard ni au scoreur. | |
| 4.7 | Combien d'événements au maximum dans une alerte ? | 32 (`ALERT_EVENTS_MAX`) | Une alerte garde la liste des événements qui l'ont déclenchée (pour les afficher). Une taille maximale fixe évite l'allocation dynamique, comme en 3.5. Au-delà, on ne garde que les premiers. | |
| 4.8 | Stockage : SQLite ou fichier append-only (le README cite les deux) ? | SQLite | SQLite : une vraie base dans un fichier, avec des requêtes SQL pour filtrer par date ou par type. Append-only : on ajoute une ligne JSON par événement à la fin d'un fichier, très simple à écrire, mais chaque recherche relit tout le fichier. | |
| 4.9 | Durée de conservation des événements | Pas de purge au début | Faut-il supprimer automatiquement les vieux événements pour que la base ne grossisse pas sans fin ? Avec le volume d'un labo, ce n'est pas un problème au début. | |
| 4.10 | Le stockage renvoie des tableaux alloués : bon modèle de mémoire ? | Oui, libérés par `storage_free_list()` | Quand l'API demande « les 100 dernières alertes », soit le stockage alloue le tableau et l'appelant le libère avec `storage_free_list()`, soit l'appelant fournit un tableau de taille fixe que le stockage remplit. C'est une question de qui alloue et qui libère, pour éviter les fuites (les tests tournent sous ASan). | |

## 5. Scoreur et vérité terrain (`contracts/ground-truth.md`, `scorer.h`)

| # | Question | Proposition | Explication | Décision |
| --- | --- | --- | --- | --- |
| 5.1 | Quand une alerte correspond-elle à une action ? | Même technique, même attaquant ou cible, et alerte entre le début et la fin de l'action plus une marge | Le scoreur compare les alertes du SIEM aux attaques réellement lancées par le labo (la vérité terrain). Il faut une règle précise pour dire « cette alerte a détecté cette attaque », sinon on ne peut pas compter les détections. | |
| 5.2 | Valeur de cette marge | 60 secondes | Le SIEM peut alerter un peu après la fin de l'attaque (délai de lecture des logs, fenêtre de la règle). La marge est le retard toléré pour que l'alerte compte encore. | |
| 5.3 | Qu'est-ce qu'un faux positif ? | Une alerte qui ne correspond à aucune action | Sert à mesurer la précision du SIEM. Cas à trancher : deux alertes pour la même attaque, est-ce un doublon ignoré ou un faux positif ? | |
| 5.4 | Temps de détection : à partir du début ou de la fin de l'action ? | Du début | Mesure la rapidité du SIEM. Depuis le début : le temps pendant lequel l'attaquant agit sans être vu. Depuis la fin : seulement le retard de traitement. | |
| 5.5 | Champs de la vérité terrain | Ceux du brouillon (`id`, `technique`, `mitre`, `attacker`, `target`, `start_ms`, `end_ms`, `expected_type`) | Les informations que le labo enregistre pour chaque attaque lancée, et que le scoreur lit pour apparier les alertes. Détail dans `contracts/ground-truth.md`. | |
| 5.6 | Comment nomme-t-on une session de test (run) ? | `lab/runs/<AAAA-MM-JJ_HHMM>/` | Un run est une session où l'on lance des scénarios du labo. Son nom sert de dossier pour la vérité terrain et de paramètre pour demander le score à l'API. | |
| 5.7 | Le score se calcule sur quel run, et quand ? | Sur demande, `/api/score?run=<nom>` | Soit le score se calcule quand le dashboard le demande pour un run choisi, soit automatiquement à la fin de chaque run. | |

## 6. API et dashboard (`contracts/api.md`)

| # | Question | Proposition | Explication | Décision |
| --- | --- | --- | --- | --- |
| 6.1 | Port de l'API | 8080 | Le port où écoute le backend. Le front de développement (Vite) est sur 5173, il ne faut pas de conflit avec un autre service du labo. | |
| 6.2 | Pagination | `since` (ms) et `limit` | Le dashboard récupère les données par morceaux au lieu de tout charger. `since` : à partir de cette date ; `limit` : combien au maximum. Alternative : des pages numérotées (`page=2`), moins adaptées à un flux qui grossit en continu. | |
| 6.3 | Format des erreurs | `{"error": "message"}` avec le code HTTP adapté | La forme de la réponse quand une requête échoue, pour que le front affiche toujours un message clair de la même façon. | |
| 6.4 | Authentification | Aucune, l'API n'écoute que sur la machine locale | Faut-il un login pour lire l'API ? Sans, n'importe qui qui atteint le port voit les alertes : d'où l'écoute limitée à la machine locale. | |
| 6.5 | CORS | Autoriser `http://localhost:5173` en développement | Par défaut, le navigateur bloque une page (le front sur 5173) qui appelle un autre port (l'API sur 8080). CORS, c'est l'API qui autorise explicitement le front à l'appeler. | |
| 6.6 | Messages du WebSocket | `{"kind": "alert", "data": {...}}`, d'autres `kind` plus tard | Le WebSocket pousse les nouvelles alertes au dashboard en direct. `kind` dit ce que contient le message, pour pouvoir ajouter d'autres types (événements, score) sans casser le front. | |
| 6.7 | Pages du dashboard | Timeline, alertes, score par technique, chaînes d'attaque | Les écrans à construire. Timeline : les événements dans l'ordre. Chaînes d'attaque : les alertes reliées entre elles (scan, puis bruteforce, puis connexion réussie). | |
| 6.8 | Front : routing et gestion d'état | React Router, état local et hooks (pas de librairie d'état) | React Router pour passer d'une page à l'autre. Pour les données, les hooks React suffisent tant que les pages ne partagent pas beaucoup d'état ; sinon une librairie comme Zustand ou Redux. | |

## 7. Labo (`contracts/lab.md`, `lab/`)

| # | Question | Proposition | Explication | Décision |
| --- | --- | --- | --- | --- |
| 7.1 | Les trois cibles | `cible-ssh` (sshd), `cible-web` (nginx), `cible-poste` (poste Linux) | Les machines que le labo attaque. Chacune produit un type de log différent que le SIEM doit lire : auth.log, logs nginx, télémétrie de l'agent. | |
| 7.2 | Applications vulnérables sur les cibles ? | Mots de passe faibles sur ssh, une application web vulnérable (DVWA ou équivalent) | Ce qui rend les attaques possibles et réalistes. DVWA est une application web volontairement vulnérable (injections SQL, XSS…), faite pour s'entraîner. | |
| 7.3 | Format de la télémétrie de `cible-poste` (`agent.jsonl`) | Une ligne JSON par évènement, champs communs `type`/`timestamp_ms`/`host` ; `new_process` (pid, ppid, user, exe, cmdline) et `outbound_conn` (pid, proc, dest_ip, dest_port, proto). Détail : `lab/bank/poste_default/README.md`. À confirmer avec le domaine A avant de le figer dans `contracts/lab.md`. | L'agent de `cible-poste` écrit ce qui s'y passe (processus lancés, connexions sortantes). Le domaine A doit le parser, d'où l'accord à trouver avant de le figer. | |
| 7.4 | Comment la produire (script maison, auditd, autre) ? | Agent maison léger en Python (`bank/poste_default/agent.py`), sonde `/proc` | Alternative : auditd, l'outil d'audit standard de Linux, plus complet mais plus lourd à configurer dans un conteneur et à parser. | |
| 7.5 | Outils de l'attaquant | nmap, hydra, curl | Les outils lancés depuis le conteneur attaquant : nmap pour scanner les ports, hydra pour essayer des mots de passe en masse, curl pour les requêtes web. | |
| 7.6 | Langage des scénarios | Bash, ou Python si la logique devient complexe | Un scénario enchaîne des commandes d'attaque. Bash suffit pour lancer des outils ; Python dès qu'il faut des boucles, des conditions ou écrire la vérité terrain proprement. | |
| 7.7 | Premières techniques à scénariser | `port_scan`, `ssh_bruteforce`, `web_scan` | Par quoi commencer. Chaque technique a besoin de son scénario, de sa règle de détection et d'un nom commun aux deux pour que le scoreur les apparie. | |
| 7.8 | Format des logs nginx | `combined` | Format des lignes du journal d'accès nginx. `combined` est le format standard (IP, date, requête, code, taille, referer, user-agent), connu de tous les outils. Alternative : un format JSON, plus facile à parser mais moins réaliste. | |

## 8. Fixtures (`contracts/fixtures/`)

| # | Question | Proposition | Explication | Décision |
| --- | --- | --- | --- | --- |
| 8.1 | Format des fixtures | Fichiers JSON Lines, lus avec cJSON dans les tests | Les fixtures sont de faux exemples de données (événements, alertes) rangés dans `contracts/fixtures/`, pour tester un module sans attendre le code des autres. JSON Lines : un objet JSON par ligne. | |
| 8.2 | Qui écrit les premières ? | Chacun celles de ce qu'il produit (A les événements, B les alertes, le labo la vérité terrain) | Celui qui produit une donnée sait à quoi elle ressemble : il en publie des exemples pour que les modules en aval testent dessus. | |
| 8.3 | Échantillons de logs réels pour les parsers | Récupérés depuis le labo, anonymisés | Pour tester les parsers sur de vrais logs plutôt que des lignes inventées. Anonymisés : sans vraie IP ni vrai nom ; ici tout vient du labo, donc peu sensible. | |
