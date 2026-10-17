#!/usr/bin/env bash
# Start everything for SIEM-Purple in one command:
#   - the shared lab network and log volume,
#   - the SIEM backend (detection side),
#   - the lab (attacker box + web control panel on http://127.0.0.1:8090).
#
# Needs Docker running. The SIEM step is non-fatal: if the backend is still
# being built it is skipped and the lab starts anyway.
set -uo pipefail
cd "$(dirname "$0")"

echo "== SIEM backend =="
if ! docker compose up -d --build siem; then
  echo "warning: le SIEM n'a pas démarré (backend en cours de dev ?). On continue sans lui." >&2
fi

echo "== Labo (réseau, attaquant, page de contrôle) =="
exec ./lab/bin/start.sh
