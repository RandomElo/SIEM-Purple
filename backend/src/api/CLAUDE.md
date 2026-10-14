# Module api (domaine C. Exposition)

Serveur mongoose : endpoints REST et WebSocket décrits dans `contracts/api.md`.

- Périmètre : `backend/src/api/`, `backend/src/app/` et `frontend/` uniquement.
- Utilise : `siem/storage.h`, `siem/scorer.h`, `siem/alert.h`. Contrats en lecture seule.
- Le format JSON suit exactement `contracts/api.md`. Ne pas l'étendre sans
  accord des trois.
- Tests : appeler les handlers avec un stockage factice, vérifier le JSON produit.
