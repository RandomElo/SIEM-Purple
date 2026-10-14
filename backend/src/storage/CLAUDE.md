# Module storage (domaine B. Cœur)

Persiste événements et alertes dans SQLite.

- Périmètre : `backend/src/storage/`, `detection/`, `scorer/` uniquement.
- Implémente : `siem/storage.h`. Dépend de : `siem/event.h`, `siem/alert.h`.
  Contrats en lecture seule.
- Tests : base SQLite en mémoire (`:memory:`), jamais de fichier sur disque.
- Requêtes préparées uniquement, jamais de SQL construit par concaténation.
