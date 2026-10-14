# Module parsers (domaine A. Ingestion)

Transforme une ligne brute en `event_t`. Fonctions pures, sans I/O.

- Périmètre : `backend/src/parsers/` et `backend/src/collectors/` uniquement.
- Produit des `event_t` (`siem/event.h`). Contrat en lecture seule.
- TDD : un test par format, ligne brute connue en entrée, `event_t` attendu en
  sortie. Inclure les lignes malformées (le parser doit les rejeter sans crash).
