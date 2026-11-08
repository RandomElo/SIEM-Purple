# Module parsers (domaine A. Ingestion)

Transforme une ligne brute en `event_t`. Fonctions pures, sans I/O.

- Périmètre : `backend/src/parsers/` et `backend/src/collectors/` uniquement.
- Produit des `event_t` (`siem/event.h`). Contrat en lecture seule.
- Formats d'entrée : `auth.log` (syslog), `access.log` nginx (`lab_combined`,
  format dans `contracts/lab.md`), la sortie texte de tcpdump des capteurs
  réseau (un SYN reçu par ligne, ou une réponse avec données de la cible
  elle-même, format dans `contracts/lab.md`) et la télémétrie du poste
  `agent.jsonl` (JSON Lines, types `new_process` et `outbound_conn` ; champs
  dans `contracts/lab.md`).
- Une ligne illisible renvoie une erreur et une raison courte (en anglais) ; le
  collecteur la transmet en `rejected_line_t` et elle reste affichée telle
  quelle dans l'interface (`GET /api/rejected`).
- TDD : un test par format, ligne brute connue en entrée, `event_t` attendu en
  sortie. Inclure les lignes malformées (le parser doit les rejeter sans crash).
