# SIEM-Purple

Un SIEM miniature conçu comme **cible instrumentée** pour un labo purple team.
Il observe la télémétrie d'un environnement contrôlé, détecte les actions
offensives qui s'y produisent, et **note** ce qui a été vu — pour mesurer
objectivement la furtivité d'un harness offensif, sans être l'outil d'attaque
lui-même.

Le principe directeur : **celui qui agit n'est pas celui qui juge.** Le harness
agit, le SIEM observe depuis l'extérieur comme un vrai défenseur, et un scoreur
indépendant confronte les deux. C'est cette séparation qui rend l'évaluation
honnête.

## La boucle purple team

```
 ┌──►  Harness (attaque)  ──►  Environnement cible  ──►  Télémétrie
 │          │                                                │
 │          ▼                                                ▼
 │    Vérité terrain                                  SIEM (détection)
 │    (ce que le harness                                     │
 │     a réellement fait)                                    ▼
 │          │                                             Alertes
 │          └──────────────►  Scoreur  ◄────────────────────┘
 │                               │
 │                               ▼
 │                     Rapport : matrice de confusion
 │           (vrais positifs · faux négatifs · temps de détection)
 │                               │
 └───────────────────────────────┘
   le harness ajuste ses techniques et relance
```

Chaque action du harness devient un cas de test de détection : détectée ou
non, en combien de temps, avec quelle confiance. Le rapport du scoreur est
renvoyé au harness, qui s'en sert pour s'améliorer : il garde les techniques
passées sous le radar, retravaille celles qui ont été détectées, puis relance
une campagne. Le SIEM, lui, ne change pas pendant la boucle : il reste le juge
fixe qui permet de comparer une campagne à la suivante.

### Le harness, finalité du projet

La finalité est de brancher un harness offensif sur ce SIEM. Pour l'instant, le
harness n'existe pas : le labo (`lab/`) le remplace par des scénarios d'attaque
simples et scriptés (`ssh_bruteforce`, `port_scan`…), écrits uniquement pour
vérifier le fonctionnement de base de la chaîne (télémétrie, détection, vérité
terrain, score). Ces scénarios produisent la même vérité terrain que le futur
harness (`contracts/ground-truth.md`), si bien que le brancher ensuite ne
demandera aucun changement côté SIEM.

---

## Architecture

| Composant | Rôle | Domaines touchés |
|---|---|---|
| **Collecteurs** | Ingestion des sources (auth, syslog, réseau, agent) | réseau, I/O, concurrence |
| **Normalisation** | Parsing de chaque format vers un schéma d'événement commun | parsing, structures de données |
| **Moteur de détection** | Règles par signature, seuils/fenêtres, corrélation multi-sources | algorithmique, temps réel |
| **Stockage** | Événements et alertes (SQLite ou append-only) | bases de données |
| **Scoreur** | Confronte détections ↔ vérité terrain | métriques, évaluation |
| **Tableau de bord** | Timeline, score par règle, chaînes d'attaque | interface |

---

## Le schéma d'événement commun

Tout le pipeline dépend d'un format d'événement unique vers lequel chaque
collecteur normalise :

```
Event {
    timestamp     // epoch en millisecondes UTC (heure réelle)
    source        // auth | network | web | agent
    type          // auth_fail, port_scan, new_process, outbound_conn, ...
    actor         // qui / d'où (IP, user, pid)
    target        // vers quoi (hôte, port, fichier)
    severity      // info | low | medium | high, fixée par la détection
    raw           // ligne brute d'origine (traçabilité)
    details       // chaîne JSON, champs spécifiques à la source
}
```

Les champs texte ont une taille fixe. Un parser qui ne comprend pas une ligne
renvoie une erreur, et la ligne reste visible dans l'interface.

---

## Moteur de détection

- **Signatures** — patterns connus (échecs d'auth en rafale, balayage de ports,
  user-agent suspect).
- **Seuils & fenêtres** — N événements en T secondes (fenêtre glissante).
- **Corrélation multi-sources** — chaîner des événements : un scan réseau *suivi*
  d'une tentative d'auth = une chaîne d'attaque, scorée plus haut qu'un
  événement isolé.
- **Baseline comportementale** — écart statistique simple par rapport au normal.

---

## Le scoreur (cœur de l'évaluation)

Le harness émet en parallèle sa **vérité terrain** : un journal horodaté de ce
qu'il a réellement fait. Le SIEM produit ses détections **sans y avoir accès**.
Le scoreur compare les deux après coup :

```
vérité terrain  vs  détections
        │
        ▼
  ┌───────────────┬──────────────────┐
  │ Vrai positif  │ Faux négatif     │  ← le faux négatif = technique furtive
  │ (vu, à raison)│ (passé sous radar)│
  ├───────────────┼──────────────────┤
  │ Faux positif  │ + temps de       │
  │ (fausse alerte)│  détection/action│
  └───────────────┴──────────────────┘
```

La **matrice de confusion** est la métrique finale : elle dit précisément
quelles techniques passent inaperçues et lesquelles sont bruyantes.

---

## Méthodologie : TDD (test-driven development)

Le projet est développé en **TDD** : on écrit d'abord les tests — ceux qui sont
censés passer une fois la fonctionnalité en place — puis on écrit le code
jusqu'à ce qu'ils passent. Le cycle, par unité :

```
1. RED    — écrire un test qui décrit le comportement attendu (il échoue)
2. GREEN  — écrire le minimum de code pour le faire passer
3. REFACTOR — nettoyer le code, les tests restent verts
```

Concrètement, sur ce projet :

- **Parsers** — pour chaque format de log, un test fournit une ligne brute
  connue et vérifie l'`Event` normalisé attendu, *avant* d'écrire le parser.
- **Règles de détection** — un test donne une séquence d'événements et attend
  (ou non) une alerte, avec sa sévérité et son timing.
- **Scoreur** — un test fournit une vérité terrain et des détections fixées, et
  vérifie la matrice de confusion produite.

Le schéma d'événement commun étant au centre, c'est l'endroit idéal pour
commencer : des événements de test déterministes alimentent tout le reste.

**Tester pour de vrai, pas seulement en bouchonné.** Un test qui remplace une
dépendance externe (Docker, conteneurs, réseau) par un faux prouve la logique,
pas que la chaîne marche. Dès qu'une partie a une dépendance réelle, elle a
aussi un test d'intégration qui l'exécute vraiment (par exemple
`lab/tests/integration_test.sh` déploie les cibles et lance toutes les attaques), et
c'est celui-là qui doit être vert avant de déclarer la tâche finie. Un
assistant IA qui a accès à l'environnement lance lui-même ces tests réels.

**Le TDD s'applique à tout**, frontend, scripts, Dockerfile et VM du labo
compris. Pour ceux qui codent avec Claude Code, des hooks versionnés dans
`.claude/` l'imposent (Claude refuse d'écrire du code avant son test), et le
skill `tdd` décrit comment tester chaque partie : voir
[`.claude/skills/tdd/SKILL.md`](.claude/skills/tdd/SKILL.md).

**Pile de test (indicative)** : un framework léger en C ([Unity], [Criterion] ou
un simple `assert`), exécuté via `make test`, et en CI à chaque push.

[Unity]: https://github.com/ThrowTheSwitch/Unity
[Criterion]: https://github.com/Snaipe/Criterion

---

## Feuille de route

Chaque étape suit le cycle RED → GREEN → REFACTOR (tests d'abord).

1. Figer le schéma d'événement commun.
2. Un collecteur + un parser de bout en bout.
3. Stockage + une première règle de détection.
4. Scoreur + format de vérité terrain.
5. Multiplier collecteurs et règles.
6. Corrélation multi-sources.
7. Tableau de bord.

---

## Répartition du travail

Chaque domaine a un seul responsable, qui est le seul à modifier ses dossiers.
Inscrivez votre nom dans la colonne « Responsable ». Les règles de travail
(git, IA, modification des contrats) sont dans [`CONTRIBUTING.md`](CONTRIBUTING.md).

| Domaine | Responsable | Contenu | Dossiers |
|---|---|---|---|
| A. Ingestion | _à compléter_ | Collecteurs et parsers | `backend/src/collectors/`, `backend/src/parsers/` |
| B. Cœur | _à compléter_ | Stockage, détection, scoreur | `backend/src/storage/`, `backend/src/detection/`, `backend/src/scorer/` |
| C. Exposition | _à compléter_ | Programme principal (`main.c`), API REST/WebSocket, dashboard | `backend/src/app/`, `backend/src/api/`, `frontend/` |
| Labo | Eloi | Cibles Docker et scénarios d'attaque simples, en attendant le harness | `lab/` |

### Contrats

Un contrat décrit comment deux domaines se parlent. **Est un contrat tout
fichier situé dans `backend/include/siem/` ou dans `contracts/`, et rien
d'autre.** Ces fichiers n'appartiennent à personne : on ne les modifie qu'avec
l'accord des trois.

| Contrat | Décrit | Implémenté par | Utilisé par |
|---|---|---|---|
| `backend/include/siem/event.h` | Le schéma `event_t` commun | A (parsers) | B, C |
| `backend/include/siem/alert.h` | Une alerte `alert_t` | B (detection) | B (storage, scorer), C (api) |
| `backend/include/siem/collector.h` | Démarrer et arrêter les collecteurs, recevoir les événements | A (collectors) | C (app) |
| `backend/include/siem/detection.h` | Envoyer un événement au moteur, recevoir les alertes | B (detection) | C (app) |
| `backend/include/siem/storage.h` | Enregistrer et relire événements et alertes | B (storage) | C (app, api) |
| `backend/include/siem/scorer.h` | Calculer la matrice de confusion | B (scorer) | C (api) |
| `contracts/api.md` | Le JSON des endpoints REST et du WebSocket | C (api) | C (frontend) |
| `contracts/ground-truth.md` | Le format de la vérité terrain | Labo | B (scorer) |
| `contracts/lab.md` | Réseau, emplacement des logs des cibles et de la vérité terrain | Labo | A (collectors), B (scorer) |
| `contracts/fixtures/` | Données d'exemple pour les tests | les trois | tous les tests |

Le dossier `log_agent/` contient un journal par personne (`log_agent/<prenom>.md`),
tenu par son IA : chacun n'écrit que dans le sien.

Fichiers partagés qui ne sont pas des contrats, mais qu'on ne modifie aussi qu'à
trois : `backend/CMakeLists.txt`, `backend/Dockerfile`, `backend/.clang-format`,
`backend/.clang-tidy`, `backend/tests/` (tests des contrats), `docker-compose.yml`,
`Makefile`, `CLAUDE.md`, `CONTRIBUTING.md`, `README.md`, `.claude/settings.json`,
`.claude/hooks/`, `.claude/skills/`.

---

## Démarrage

Seul Docker est nécessaire : compilateur, CMake, bibliothèques et outils de
qualité tournent dans un conteneur, identique pour tout le monde.

```
make test     # compile le backend (ASan/UBSan) et lance tous les tests
make lint     # vérifie le formatage et lance clang-tidy
make format   # formate le code C
make shell    # ouvre un terminal dans le conteneur de développement
make up       # démarre le SIEM (make down pour l'arrêter)
make help     # liste toutes les commandes
```

Le dashboard démarre avec `docker compose --profile frontend up` une fois le
projet Vite initialisé dans `frontend/`. Le labo se branche sur le SIEM par un
réseau et un volume Docker décrits dans `contracts/lab.md`.

---

## Pile technique

**En bref.** Un **backend 100 % C** porte tout le cœur — collecteurs, parsers,
détection, scoreur — jusqu'à l'API incluse (REST + WebSocket), et parle à un
**frontend React découplé** qui affiche le dashboard. Le C est réservé au
bas niveau (réseau, parsing, concurrence) où il est pertinent et formateur ;
l'UI reste hors du C pour ne pas s'y noyer. Les deux moitiés se testent chacune
de leur côté, en TDD, et une CI vérifie tout à chaque push.

Plateforme : **Linux** (télémétrie via `/proc`, journald, `auth.log`).

### Backend (cœur en C)

| Terme | Rôle |
|---|---|
| **C11** | Version 2011 du C, celle utilisée ; conforts modernes, toujours bas niveau. |
| **CMake** | Génère le build multi-modules à partir d'une description unique. |
| **libpcap** | Capture de paquets réseau (derrière Wireshark/tcpdump) ; alimente les collecteurs. |
| **`epoll` / pthreads** | Ingestion temps réel : une boucle d'événements ou un thread par source. |
| **SQLite** | Base SQL dans un seul fichier, sans serveur ; stocke événements et alertes. |
| **cJSON** | Lecture/écriture de JSON en C ; sérialise événements et vérité terrain. |
| **mongoose** | Serveur HTTP + WebSocket en un fichier ; expose l'API et pousse les alertes. |
| **REST** | API par URL (`/api/events`) renvoyant du JSON ; le front demande, le back répond. |
| **WebSocket** | Connexion permanente bidirectionnelle ; le serveur pousse les alertes en direct. |

### Frontend (dashboard)

| Terme | Rôle |
|---|---|
| **Vite** | Outil de dev front : serveur local instantané + build optimisé. |
| **React** | Interface en composants réutilisables pilotés par l'état. |
| **TypeScript** | JavaScript typé ; attrape les erreurs avant l'exécution. |
| **Tailwind** | CSS par classes utilitaires ; stylisation rapide, thème sombre. |
| **Recharts** | Graphiques React : timelines, barres, courbes pour détections et scores. |

### Tests (TDD)

| Terme | Rôle |
|---|---|
| **Unity** | Framework de test unitaire C minimaliste ; idéal pour démarrer en TDD. |
| **Vitest** | Équivalent côté front, intégré à Vite ; teste React et TypeScript. |

### Qualité & CI

| Terme | Rôle |
|---|---|
| **clang-format** | Formate le code C selon un style unique et cohérent. |
| **clang-tidy** | Analyse statique : repère bugs probables et mauvaises pratiques. |
| **ASan** | AddressSanitizer : détecte les erreurs mémoire à l'exécution. |
| **UBSan** | UndefinedBehaviorSanitizer : repère les comportements indéfinis. |
| **GitHub Actions** | CI : recompile, relance les tests et le lint à chaque push ; signale sans bloquer. |

### Endpoints de l'API C

| Endpoint | Rôle |
|---|---|
| `GET /api/events` | Flux d'événements normalisés. |
| `GET /api/alerts` | Alertes de détection. |
| `GET /api/score` | Matrice de confusion du scoreur. |
| `WS /ws/live` | Alertes poussées en temps réel. |

---

## Licence

MIT suggéré pour un projet libre