# Module scorer (domaine B. Cœur)

Confronte la vérité terrain (`contracts/ground-truth.md`) aux alertes et produit
la matrice de confusion.

- Périmètre : `backend/src/scorer/`, `storage/`, `detection/` uniquement.
- Implémente : `siem/scorer.h`. Dépend de : `siem/alert.h`. Contrats en lecture seule.
- TDD : vérité terrain et alertes fixées en entrée, matrice attendue en sortie.
- Seul module autorisé à lire la vérité terrain (`/var/lib/siem/runs/` en production,
  voir `contracts/lab.md`).
