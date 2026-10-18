# Organisation de l'équipe

Nous sommes trois à travailler en parallèle, chacun assisté d'une IA. Ce
document fixe qui touche à quoi et comment on partage le code, pour que personne
(humain ou IA) ne casse le travail des autres.

## Domaines

Chaque dossier a un seul propriétaire. On ne modifie pas le dossier d'un autre
sans en parler avec lui, même pour une petite correction.

La répartition des domaines et le nom de chaque responsable sont dans le
[README](README.md#répartition-du-travail).

Les tests d'un module vivent dans son dossier (`backend/src/<module>/tests/`),
pour que chacun reste dans son périmètre.

## Contrats

La liste des contrats (qui les implémente, qui les utilise) est dans le
[README](README.md#contrats). Règle simple : tout fichier de
`backend/include/siem/` ou de `contracts/` est un contrat.

Un domaine n'utilise jamais le code d'un autre domaine autrement que par ces
contrats. Les en-têtes internes d'un module restent dans son dossier.

Règles :

1. On les fige ensemble pendant la phase 0, avant de travailler en parallèle.
2. Ensuite, on ne modifie un contrat qu'après en avoir parlé aux deux autres
   sur Discord, dans un commit à part qui ne touche que le contrat (et ses fixtures).
3. On n'adapte jamais un contrat pour faire passer un test de son module. Si le
   contrat ne convient pas, on en parle d'abord.

Grâce aux fixtures, personne n'attend personne : le cœur teste ses règles avec
des `Event` écrits à la main, le dashboard tourne sur des JSON factices
conformes à `contracts/api.md`.

## Phase 0 (à trois, avant tout le reste)

Les choix d'équipe (schéma d'événement, contrats, stockage, labo, licence…)
sont tranchés et reportés dans le README, les contrats et les docs. Reste à
valider ensemble :

- [ ] Valider les en-têtes de `backend/include/siem/` (types, signatures, tailles).
- [ ] Valider `contracts/api.md` et `contracts/ground-truth.md`.
- [ ] Écrire les premières fixtures dans `contracts/fixtures/`.
- [x] Mettre en place CMake + Unity + `make test` dans Docker.
- [ ] Valider `contracts/lab.md` avec le responsable du labo.
- [x] Inscrire les responsables dans le tableau du README.

## Workflow git

Chacun pousse directement sur `main`. Comme chacun reste dans ses dossiers, les
conflits sont rares ; ces habitudes suffisent à les éviter :

- Récupérer le travail des autres avant de commencer et avant de pousser :
  `git pull --rebase`. À faire une fois par poste dans le dépôt :
  `git config pull.rebase true`, pour qu'un simple `git pull` fasse le rebase.
- Petits commits fréquents, un sujet par commit, en français, préfixés par le
  module : `parsers: ajoute le parsing des échecs de mot de passe d'auth.log`.
- Lancer `make test` et `make lint` avant de pousser (et `make front-test`,
  `make front-lint` si le dashboard a changé) : on ne pousse pas de code
  qui casse le build. Ces commandes tournent dans Docker, rien d'autre à installer.
- Avec Claude Code, les hooks TDD du projet (`.claude/settings.json`) demandent
  `node` dans le PATH. Leurs tests : `node --test .claude/hooks/tests/*.test.js`.
- Un commit ne touche qu'un seul domaine. Un changement de contrat est un
  commit à part, annoncé aux deux autres.

## Points d'entrée partagés (`start.sh`)

Les scripts de démarrage `start.sh` (racine) et `lab/bin/start.sh` sont tenus
par Eloi (domaine C / labo) : lui seul les modifie directement, pour qu'ils ne
cassent pour personne.

Si quelqu'un d'autre a besoin d'un changement dans l'un de ces scripts, il ne
l'édite pas en place : il crée à côté une copie datée `start-<timestamp>.sh`
avec sa proposition (par exemple `start-20261017-1530.sh`) et la commite. Eloi
la récupère au prochain `pull`, la reporte dans `start.sh`, puis supprime la
copie. On ne garde ainsi qu'un seul `start.sh`, corrigé par son propriétaire.

## Suivi

Chaque dossier a son fichier de tâches (par exemple `lab/TODO.md`), tenu par
son responsable. On y note une tâche avant de commencer, pour savoir à tout
moment qui fait quoi.

## Journal des agents

Le dossier `log_agent/` contient un journal par personne
(`log_agent/<prenom>.md`). L'IA de chacun y ajoute une entrée à la fin de
chaque tâche : ce qui a été fait, les fichiers touchés, les décisions prises et
ce qui reste à faire. On peut ainsi voir à tout moment ce que font les agents
des autres. Chacun n'écrit que dans son propre fichier. Le format est dans
[`log_agent/README.md`](log_agent/README.md).

## Docs à jour

Une modification (code, règle, contrat, organisation) n'est finie que quand
toutes les docs qui en parlent sont à jour : `README.md`, `CONTRIBUTING.md`, les
`CLAUDE.md`, et `docs/guide-claude-chat.md` pour ceux qui utilisent Claude dans
le navigateur. Une règle ajoutée dans `CLAUDE.md` doit aussi être ajoutée au
guide, sinon les utilisateurs du navigateur ne la voient jamais.

Le `README.md` reste concis. Le détail (conception d'un module, choix
techniques, procédures) va dans un document à part, `docs/<sujet>.md` ou le
`README.md` du dossier concerné, avec un lien depuis le `README.md` racine.

## Travailler avec une IA

- Claude Code lit automatiquement `CLAUDE.md` à la racine et celui du dossier
  dans lequel il travaille. Ces fichiers sont versionnés et communs à tous.
- Pour Claude utilisé dans le navigateur (claude.ai), voir
  [`docs/guide-claude-chat.md`](docs/guide-claude-chat.md).
- L'IA ne lance aucune commande git et ne prépare pas le commit : elle suggère
  seulement le message de commit. C'est vous qui
  faites `git pull --rebase`, `git add`, `git commit` et `git push`.
- Relisez toujours le diff avant de commiter : une IA a tendance à « améliorer »
  du code hors de son périmètre.
