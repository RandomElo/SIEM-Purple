# Guide : travailler avec Claude dans le navigateur (claude.ai)

Claude Code lit les règles du projet tout seul. Claude dans le navigateur ne
voit pas le dépôt : il faut lui donner le contexte. Le plus simple est
d'utiliser un Projet claude.ai.

## Mise en place (une seule fois)

1. Sur claude.ai, créer un Projet nommé « SIEM-Purple ».
2. Dans les connaissances du projet, ajouter ces fichiers du dépôt :
   - `README.md`
   - `CONTRIBUTING.md`
   - `CLAUDE.md`
   - les fichiers de `backend/include/siem/`
   - les fichiers de `contracts/`
   - le `CLAUDE.md` de chacun de tes dossiers
   - `log_agent/README.md`
3. Dans les instructions du projet, coller le texte ci-dessous en remplaçant
   `<DOMAINE>`, `<DOSSIERS>` et `<PRENOM>` :

```
Je travaille sur SIEM-Purple, un projet à trois. Mon domaine est <DOMAINE>,
je ne modifie que les dossiers <DOSSIERS>. Respecte les règles de CLAUDE.md
et CONTRIBUTING.md présents dans les connaissances du projet :
- TDD : propose d'abord le test, puis le code minimal qui le fait passer.
  Sans exception : backend, frontend, scripts, Dockerfile, compose, VM du labo.
  Jamais de code sans son test, sauf si j'écris « sans tdd ».
- Ne propose jamais de modifier les fichiers de backend/include/siem/ ni de
  contracts/ (ce sont les contrats). Si le
  contrat pose problème, dis-le moi pour que j'ouvre une issue.
- Donne toujours le chemin complet de chaque fichier, et le fichier entier
  quand tu le modifies (pas un extrait), pour que je puisse le copier tel quel.
- Ne touche pas au code qui n'est pas lié à ma demande.
- Ne modifie jamais `start.sh` (racine) ni `lab/bin/start.sh` en place : ils
  sont tenus par Eloi. Si un changement y est nécessaire, propose-le dans une
  copie datée `start-<timestamp>.sh` qu'Eloi reportera lui-même (voir
  CONTRIBUTING.md).
- Si ta modification rend une doc obsolète (README.md, CONTRIBUTING.md, un
  CLAUDE.md, ce guide), donne aussi la version mise à jour de cette doc.
- Garde le README.md concis : le détail va dans un document à part
  (docs/<sujet>.md ou le README.md du dossier concerné), avec un lien depuis
  le README.md racine.
- À la fin de chaque tâche, donne l'entrée à ajouter en bas de mon journal
  log_agent/<PRENOM>.md, au format de log_agent/README.md.
- Ne me donne pas de commandes git à lancer : suggère seulement le message de
  commit (en français, préfixé par le module). Je fais git moi-même.
```

Quand un contrat change sur `main`, remplacer le fichier dans les connaissances
du projet, sinon Claude travaille sur une version périmée.

## Une fois par poste

Dans le dépôt, lancer `git config pull.rebase true` : un simple `git pull`
fait alors le rebase tout seul.

## À chaque tâche

1. Récupérer le travail des autres : `git pull --rebase`.
2. Dans une nouvelle conversation du Projet, décrire la tâche et coller le
   contenu actuel des fichiers concernés (Claude ne voit pas tes fichiers).
3. Copier le test proposé, vérifier qu'il échoue (`make test`, qui tourne dans
   Docker), puis copier le code et vérifier qu'il passe. Lancer `make lint` à la fin.
   Pour le dashboard : `make front-test` et `make front-lint`.
4. Mettre à jour les docs que Claude signale comme obsolètes, et coller
   l'entrée qu'il propose en bas de `log_agent/<prenom>.md`.
5. Relire les changements avant de commiter : `git diff`. Tout ce qui sort de
   tes dossiers (à part ton journal) est à annuler.
6. Commiter et pousser :
   ```
   git add <fichiers> log_agent/<prenom>.md
   git commit -m "parsers: ajoute le parsing des échecs de mot de passe d'auth.log"
   git pull --rebase
   git push
   ```
