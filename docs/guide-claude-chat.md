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
3. Dans les instructions du projet, coller le texte ci-dessous en remplaçant
   `<DOMAINE>` et `<DOSSIERS>` :

```
Je travaille sur SIEM-Purple, un projet à trois. Mon domaine est <DOMAINE>,
je ne modifie que les dossiers <DOSSIERS>. Respecte les règles de CLAUDE.md
et CONTRIBUTING.md présents dans les connaissances du projet :
- TDD : propose d'abord le test, puis le code minimal qui le fait passer.
- Ne propose jamais de modifier les fichiers de backend/include/siem/ ni de
  contracts/ (ce sont les contrats). Si le
  contrat pose problème, dis-le moi pour que j'ouvre une issue.
- Donne toujours le chemin complet de chaque fichier, et le fichier entier
  quand tu le modifies (pas un extrait), pour que je puisse le copier tel quel.
- Ne touche pas au code qui n'est pas lié à ma demande.
```

Quand un contrat change sur `main`, remplacer le fichier dans les connaissances
du projet, sinon Claude travaille sur une version périmée.

## À chaque tâche

1. Récupérer le travail des autres : `git pull --rebase`.
2. Dans une nouvelle conversation du Projet, décrire la tâche et coller le
   contenu actuel des fichiers concernés (Claude ne voit pas tes fichiers).
3. Copier le test proposé, vérifier qu'il échoue (`make test`, qui tourne dans
   Docker), puis copier le code et vérifier qu'il passe. Lancer `make lint` à la fin.
4. Relire les changements avant de commiter : `git diff`. Tout ce qui sort de
   tes dossiers est à annuler.
5. Commiter et pousser :
   ```
   git add <fichiers>
   git commit -m "parsers: parse auth.log failed password"
   git pull --rebase
   git push
   ```
