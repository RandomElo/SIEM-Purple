# Module detection (domaine B. Cœur)

Règles par signature, seuils/fenêtres glissantes, corrélation multi-sources.

- Périmètre : `backend/src/detection/`, `storage/`, `scorer/` uniquement.
- Implémente : `siem/detection.h`, produit des `alert_t` (`siem/alert.h`).
  Dépend de : `siem/event.h`. Contrats en lecture seule. Ne dépend PAS des parsers :
  les tests construisent des `event_t` à la main ou lisent `contracts/fixtures/`.
- TDD : séquence d'événements en entrée, alerte attendue (ou absence d'alerte)
  avec sévérité et timing. Le temps est injecté, jamais lu sur l'horloge.
- Le moteur n'a jamais accès à la vérité terrain.
