# Code tiers

Bibliothèques absentes des paquets Debian. Elles ne sont pas copiées dans le
dépôt : `CMakeLists.txt` les télécharge au premier build dans
`build/_deps/`, à une version fixe, et vérifie l'empreinte SHA-256 de chaque
fichier. Si un fichier téléchargé ou mis en cache ne correspond pas, il est
retéléchargé, et le build s'arrête si l'empreinte reste fausse. Le premier
build a donc besoin du réseau (comme pour Unity).

Emplacement partagé : on n'y touche qu'à trois, y compris pour les mises à
jour de sécurité. Compilé sans warnings (`-w`), hors de clang-format et
clang-tidy.

## mongoose

Serveur HTTP + WebSocket utilisé par le module `api`.

- Version : 7.23 (tag `7.23` de https://github.com/cesanta/mongoose, publiée le
  2026-08-12).
- Licence : GPL v2 (ou licence commerciale), d'où la GPL v2 du projet.
- Fichiers téléchargés et empreintes SHA-256 :
  - `mongoose.c` : `651d514ee52761c26af774d74e91346bf150c915120d967ec4332a69ea1600f5`
  - `mongoose.h` : `0ee23157099964b7ca1c7bf3e02b1b8250cbd7838a6938fed63726e720f70b0b`

Mise à jour : relever les empreintes des deux fichiers du nouveau tag (et
vérifier que la licence n'a pas changé), remplacer tag et empreintes dans
`CMakeLists.txt`, dans ce fichier et dans
`lab/tests/test_third_party_mongoose.py`, puis `make clean && make test`.
