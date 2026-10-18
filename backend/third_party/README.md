# Code tiers

Bibliothèques copiées telles quelles dans le dépôt, parce qu'elles ne sont pas
dans les paquets Debian. Emplacement partagé : on n'y touche qu'à trois, y
compris pour les mises à jour de sécurité. Exclu de clang-format et clang-tidy,
compilé sans warnings (`-w`).

## mongoose

Serveur HTTP + WebSocket utilisé par le module `api`.

- Version : 7.23 (tag `7.23` de https://github.com/cesanta/mongoose, publiée le
  2026-08-12).
- Licence : GPL v2 (ou licence commerciale), d'où la GPL v2 du projet.
- Fichiers : `mongoose/mongoose.c`, `mongoose/mongoose.h`, `mongoose/LICENSE`.
- Empreintes SHA-256 :
  - `mongoose.c` : `651d514ee52761c26af774d74e91346bf150c915120d967ec4332a69ea1600f5`
  - `mongoose.h` : `0ee23157099964b7ca1c7bf3e02b1b8250cbd7838a6938fed63726e720f70b0b`
  - `LICENSE` : `f0d9cfd6f7d92f6ec061a5fb2882f67d2521a151bf09a637c33ca6181834b048`

Mise à jour : télécharger les trois fichiers du nouveau tag, vérifier que la
licence n'a pas changé, remplacer, mettre à jour version et empreintes ici,
puis `make test`.
