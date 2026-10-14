# Frontend (domaine C. Exposition)

Dashboard Vite + React + TypeScript + Tailwind + Recharts.

- Périmètre : `frontend/`, `backend/src/api/` et `backend/src/app/` uniquement.
- Les types TypeScript reflètent `contracts/api.md`, ne pas les inventer.
- Lancement : `docker compose --profile frontend up`. À l'initialisation du
  projet Vite, retirer la ligne `profiles: ["frontend"]` du service `frontend`
  dans `docker-compose.yml` (commit à part, annoncé aux autres). `frontend/Dockerfile`
  appartient à ce domaine. L'URL de l'API est dans `VITE_API_URL`.
- En développement, utiliser des données factices conformes au contrat pour ne
  pas dépendre du backend. Tests avec Vitest.
