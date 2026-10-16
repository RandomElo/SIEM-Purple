#!/usr/bin/env bash
# Post-exploitation: basic host reconnaissance on the compromised poste.
# Benign, lab-only: runs ordinary enumeration tools. Each is a short-lived
# process the host agent should observe (new_process telemetry). Small sleeps
# keep them observable by the polling agent.
set -u

run() {
  "$@" || true
  sleep 0.3
}

echo "[recon] identity and system"
run id
run uname -a
run hostname
echo "[recon] local accounts"
run cat /etc/passwd
echo "[recon] sudo rights"
run sudo -n -l
echo "[recon] done"
