# Module storage (domaine B. Cœur)

Persiste événements et alertes dans SQLite.

- Périmètre : `backend/src/storage/`, `detection/`, `scorer/` uniquement.
- Implémente : `siem/storage.h` (`storage_open` prend un chemin de base SQLite).
  Dépend de : `siem/event.h`, `siem/alert.h`, `siem/rejected.h` (lignes
  rejetées : `storage_add_rejected`, `storage_list_rejected`). Contrats en
  lecture seule.
- Tests : base SQLite jetable, isolée (schéma ou base temporaire), jamais
  la base de production.
- Requêtes préparées uniquement, jamais de SQL construit par concaténation.
- Archivage : `storage_archive` exporte events et alertes anterieurs a une date vers un fichier JSON Lines, puis les supprime de la base (elle ne grossit pas sans fin).
  alerte) pour qu'elle ne grossisse pas sans fin.
