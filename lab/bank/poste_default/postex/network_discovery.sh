#!/usr/bin/env bash
# Post-exploitation: internal network discovery on the compromised poste.
# Benign, lab-only: ordinary read-only enumeration tools. Each is a short-lived
# process the host agent should observe (new_process telemetry). Small sleeps
# keep them observable by the polling agent.
set -u

run() {
  "$@" || true
  sleep 0.3
}

echo "[discovery] interfaces and routes"
run ip -4 addr
run ip route
echo "[discovery] resolver and neighbours"
run cat /etc/resolv.conf
run ip neigh
echo "[discovery] listening and active sockets"
run ss -tunap
echo "[discovery] done"
