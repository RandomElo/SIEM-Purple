# SIEM-Purple : règles pour les assistants IA

Projet à trois développeurs travaillant en parallèle, chacun avec son IA. Lire
`README.md` (le projet) et `CONTRIBUTING.md` (l'organisation) avant toute tâche.

## Périmètre

- Ne modifier que les fichiers du domaine de la tâche en cours (voir le tableau
  « Répartition du travail » du `README.md`). Si un changement hors périmètre semble
  nécessaire, s'arrêter et le signaler au lieu de le faire.
- Est un contrat tout fichier de `backend/include/siem/` ou de `contracts/`
  (liste dans la section « Contrats » du `README.md`). Ne jamais les modifier
  dans une tâche de module : un changement de contrat est une tâche à part,
  demandée explicitement. Même règle pour les fichiers partagés listés dans le
  README (`Makefile`, `docker-compose.yml`, `backend/Dockerfile`, etc.).
- N'utiliser le code d'un autre domaine qu'à travers ces contrats, jamais en
  incluant ses en-têtes internes.
- Pas de reformatage, renommage ou refactoring opportuniste de code existant
  hors de la tâche.

## Méthode

- TDD strict : écrire le test qui échoue, puis le minimum de code pour le faire
  passer, puis nettoyer. Montrer le test avant l'implémentation. Ça vaut pour
  tout : backend, frontend, labo, scripts, Dockerfile, compose, VM. Méthode par
  partie du dépôt : skill `tdd` (`.claude/skills/tdd/SKILL.md`). Les hooks de
  `.claude/settings.json` le font respecter : un rappel à chaque prompt, et un
  refus d'écrire du code de production tant qu'aucun test n'a été écrit ou lancé
  depuis le dernier prompt. Seul le développeur peut lever la règle, en écrivant
  « sans tdd » dans son prompt.
- Utiliser les fixtures de `contracts/fixtures/` plutôt que de dépendre du code
  d'un autre module (par exemple, la détection ne dépend pas des parsers).
- Lancer `make test` et `make lint` avant de déclarer une tâche terminée
  (`make front-test` et `make front-lint` pour le dashboard). Toutes
  les commandes passent par le `Makefile` (qui utilise Docker) : ne pas
  installer de paquets sur la machine ni appeler cmake directement.
- Déclarer les tests d'un module avec `siem_add_test()` dans son
  `CMakeLists.txt` (exemple en commentaire dans chaque module).
- Une nouvelle dépendance système (paquet apt) se demande à trois, car elle
  modifie `backend/Dockerfile`.

## Documentation à jour

Un changement de code ou de doc n'est terminé que lorsque toutes les docs qui
en parlent sont à jour. Avant de conclure, chercher (`grep`) ce qui mentionne
le sujet modifié, au minimum :

- `README.md` et `CONTRIBUTING.md` ;
- les `CLAUDE.md` concernés (racine et dossiers) ;
- `docs/guide-claude-chat.md`, seule doc lue par ceux qui utilisent Claude
  dans le navigateur : toute règle ajoutée ici doit aussi y figurer ;
- `lab/README.md`, `contracts/README.md` si le sujet les touche.

Le `README.md` reste concis : il présente le projet, la répartition, les
contrats et le démarrage, puis renvoie vers le détail. Une explication longue
(conception d'un module, choix techniques, procédure) va dans un document à
part, `docs/<sujet>.md` ou le `README.md` du dossier concerné (`lab/README.md`,
`contracts/README.md`…), avec un lien depuis le `README.md` racine.

Les mettre à jour dans la même tâche. Si une de ces docs est un fichier partagé
ou appartient à un autre domaine, la modification reste soumise aux règles de
périmètre : la proposer et le signaler au lieu de la faire en silence.

## Journal de l'agent (`log_agent/`)

Chaque développeur a son journal : `log_agent/<prenom>.md` (en minuscules, sans
accents). À la fin de chaque tâche, ajouter une entrée en bas du journal de la
personne avec qui tu travailles, au format décrit dans `log_agent/README.md`.
Ne jamais modifier le journal d'un autre. Le journal se commite avec la tâche
qu'il décrit.

## Style C

- C11, `clang-format` et `clang-tidy` du dépôt, aucun warning avec `-Wall -Wextra`.
- Pas d'allocation sans libération correspondante ; les tests tournent sous ASan
  et UBSan.

## Nomenclature

Tout le code est en anglais : noms de fichiers, fonctions, types, variables et
commentaires. La documentation (`*.md`) reste en français.

### Backend C (snake_case)

Chaque module a un préfixe unique, utilisé pour ses fichiers et ses symboles
publics :

| Module | Préfixe |
|---|---|
| `collectors/` | `collector_` |
| `parsers/` | `parser_` |
| `storage/` | `storage_` |
| `detection/` | `detection_` |
| `scorer/` | `scorer_` |
| `api/` | `api_` |
| `app/` | `app_` |

| Élément | Règle | Exemple |
|---|---|---|
| Fichier source / en-tête | `<prefixe><sujet>.c` / `.h` | `parsers/parser_auth_log.c` |
| Fichier de test | `tests/test_<fichier>.c` | `parsers/tests/test_parser_auth_log.c` |
| Fonction publique | `<prefixe><verbe>_<objet>` | `parser_parse_auth_log()` |
| Fonction interne | `static`, sans préfixe | `static int read_field()` |
| Type | `snake_case_t` | `alert_t`, `detection_rule_t` |
| Valeur d'enum | `MAJUSCULES`, préfixée par l'enum | `SEVERITY_HIGH` |
| Macro, constante | `MAJUSCULES`, préfixée par le module | `DETECTION_WINDOW_MAX` |
| Variable, champ | `snake_case`, unité en suffixe | `timestamp_ms`, `window_s` |
| Garde d'inclusion | `SIEM_<FICHIER>_H` | `SIEM_PARSER_AUTH_LOG_H` |
| Fonction de test | `test_<fonction>_<cas>` | `test_parser_parse_auth_log_rejects_empty_line` |

Verbes usuels : `create`/`destroy` (allocation), `init`/`free`, `parse`,
`add`, `find`, `process`, `to_json`. Les fonctions qui peuvent échouer
renvoient `int` (0 = succès, négatif = erreur) et passent le résultat par
pointeur.

### Frontend TypeScript

| Élément | Règle | Exemple |
|---|---|---|
| Composant React | `PascalCase.tsx` | `AlertTimeline.tsx` |
| Hook | `useCamelCase.ts` | `useLiveAlerts.ts` |
| Autre fichier | `camelCase.ts` | `apiClient.ts` |
| Test | `<fichier>.test.ts(x)` | `AlertTimeline.test.tsx` |
| Type, interface | `PascalCase` | `Alert`, `ScoreReport` |
| Variable, fonction | `camelCase` | `fetchAlerts()` |
| Constante globale | `MAJUSCULES` | `API_BASE_URL` |

Les champs JSON reçus de l'API gardent le `snake_case` du contrat
(`timestamp_ms`), on ne les renomme pas côté front.

### Labo et noms partagés

- Scripts du labo en `snake_case` : `lab/scenarios/ssh_bruteforce.sh`.
- Un même nom `snake_case` désigne une technique partout : script du labo,
  champ `technique` de la vérité terrain et nom de la règle de détection
  (`ssh_bruteforce`, `port_scan`). C'est ce qui permet au scoreur de les apparier.

## Git

- Interdit à l'IA : n'exécuter aucune commande git (ni `pull`, `add`, `commit`,
  `push`, ni même `status` ou `diff`), et ne pas préparer le commit (pas de
  fichiers indexés). C'est l'utilisateur qui fait tout git lui-même.
- À la fin d'une tâche, l'IA se contente de suggérer le message de commit,
  sans lister les fichiers à inclure.
- L'équipe pousse directement sur `main`. Le rebase au `pull` doit être activé
  une fois par poste avec `git config pull.rebase true` : ensuite `git pull`
  rebase tout seul. Ne pas rappeler le rebase à chaque réponse ; vérifier
  seulement que chacun l'a activé une fois (ce rappel figure ici pour Farah,
  sur Claude Code, et dans `docs/guide-claude-chat.md` pour Thomas, sur le web).
  L'IA ne lance pas cette commande elle-même.
- Les messages suggérés suivent la convention : en français, préfixés par le
  nom du module (`parsers: ajoute le parsing des échecs de mot de passe d'auth.log`),
  un seul domaine par commit. Si la tâche touche plusieurs domaines, suggérer
  un commit par domaine.
