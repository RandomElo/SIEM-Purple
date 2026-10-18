# Module api (domaine C. Exposition)

Serveur mongoose : endpoints REST et WebSocket décrits dans `contracts/api.md`.

- Périmètre : `backend/src/api/`, `backend/src/app/` et `frontend/` uniquement.
- Utilise : `siem/storage.h`, `siem/scorer.h`, `siem/alert.h`. Contrats en lecture seule.
- Le format JSON suit exactement `contracts/api.md`. Ne pas l'étendre sans
  accord des trois.
- Tests : appeler les handlers avec un stockage factice, vérifier le JSON produit.
- Organisation : `api_json.c` sérialise (événement, alerte, score, message
  live), `api_handlers.c` répond aux requêtes sans dépendre du serveur HTTP
  (`api_response_t` : code + corps JSON). Le faux stockage des tests est
  `tests/fake_storage.c`.
- Serveur HTTP/WebSocket : `api_server.c`, sur mongoose (téléchargé par `backend/third_party/`,
  GPL v2, d'où la GPL v2 du projet). Un seul thread appelle `api_server_poll()` ;
  `api_server_broadcast()` est le seul appel sûr depuis un autre thread (file
  sous mutex vidée au poll). Testé par de vraies connexions TCP en local
  (`tests/test_api_server.c`).
