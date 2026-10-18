# Pile technique (détail)

Vue d'ensemble dans le [README](../README.md#pile-technique). Ce document
détaille chaque brique, par moitié du projet.

## Backend (cœur en C)

| Terme | Rôle |
|---|---|
| **C11** | Version 2011 du C, celle utilisée ; conforts modernes, toujours bas niveau. |
| **CMake** | Génère le build multi-modules à partir d'une description unique. |
| **libpcap** | Capture de paquets réseau (derrière Wireshark/tcpdump) ; alimente les collecteurs. |
| **`epoll`** | Ingestion temps réel : une seule boucle d'événements attend sur toutes les sources. |
| **PostgreSQL** | Base SQL stockant événements et alertes ; archivage périodique vers des ZIP pour ne pas la laisser grossir. |
| **cJSON** | Lecture/écriture de JSON en C ; sérialise événements et vérité terrain. |
| **mongoose** | Serveur HTTP + WebSocket en un fichier ; expose l'API et pousse les alertes. |
| **REST** | API par URL (`/api/events`) renvoyant du JSON ; le front demande, le back répond. |
| **WebSocket** | Connexion permanente bidirectionnelle ; le serveur pousse les alertes en direct. |

## Frontend (dashboard)

| Terme | Rôle |
|---|---|
| **Vite** | Outil de dev front : serveur local instantané + build optimisé. |
| **React** | Interface en composants réutilisables pilotés par l'état. |
| **TypeScript** | JavaScript typé ; attrape les erreurs avant l'exécution. |
| **Tailwind** | CSS par classes utilitaires ; stylisation rapide, thème sombre. |
| **Recharts** | Graphiques React : timelines, barres, courbes pour détections et scores. |

Routing avec React Router ; état local et hooks React, sans librairie d'état
dédiée tant que les pages ne partagent pas trop d'état. Pages du dashboard :
timeline, alertes, score par technique, chaînes d'attaque.

## Tests (TDD)

| Terme | Rôle |
|---|---|
| **Unity** | Framework de test unitaire C minimaliste ; idéal pour démarrer en TDD. |
| **Vitest** | Équivalent côté front, intégré à Vite ; teste React et TypeScript. |

## Qualité & CI

| Terme | Rôle |
|---|---|
| **clang-format** | Formate le code C selon un style unique et cohérent. |
| **clang-tidy** | Analyse statique : repère bugs probables et mauvaises pratiques. |
| **ASan** | AddressSanitizer : détecte les erreurs mémoire à l'exécution. |
| **UBSan** | UndefinedBehaviorSanitizer : repère les comportements indéfinis. |
| **GitHub Actions** | CI : recompile, relance les tests et le lint à chaque push ; signale sans bloquer. |

## Endpoints de l'API C

Contrat complet : [`contracts/api.md`](../contracts/api.md).

| Endpoint | Rôle |
|---|---|
| `GET /api/events` | Flux d'événements normalisés. |
| `GET /api/alerts` | Alertes de détection. |
| `GET /api/rejected` | Lignes brutes qu'aucun parser n'a comprises. |
| `GET /api/score` | Matrice de confusion du scoreur. |
| `WS /ws/live` | Alertes poussées en temps réel. |
