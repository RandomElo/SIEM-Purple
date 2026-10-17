#!/usr/bin/env bash
# One command to start the lab:
#   1. create the shared network and log volume if needed,
#   2. build and start the attacker box,
#   3. launch the web control panel (http://127.0.0.1:8090).
# Nothing else to run by hand. Needs Docker running.
set -euo pipefail
cd "$(dirname "$0")/.."

./bin/ensure_shared.sh
docker compose up -d --build attaquant
# The control server prints the URLs (local + réseau) on startup.
exec python3 control/server.py
