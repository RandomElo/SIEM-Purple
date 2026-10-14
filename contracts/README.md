# Contrats

La liste complète des contrats, avec qui les implémente et qui les utilise, est
dans la section « Contrats » du [README](../README.md#contrats).

Ce dossier contient les contrats qui ne sont pas du code C :

- `api.md` : le JSON des endpoints REST et du WebSocket.
- `ground-truth.md` : le format de la vérité terrain.
- `lab.md` : réseau, logs et vérité terrain partagés entre le labo et le SIEM.
- `fixtures/` : données d'exemple déterministes pour les tests.

Les contrats en C sont dans `backend/include/siem/`.
