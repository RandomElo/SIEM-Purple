#!/usr/bin/env bash
# Post-exploitation: credential hunting on the compromised poste. Benign,
# lab-only: reads files an attacker would look at (most fail without root, which
# is fine). Each is a short-lived process the host agent should observe
# (new_process telemetry). Small sleeps keep them observable.
set -u

run() {
  "$@" || true
  sleep 0.3
}

echo "[creds] local account and password stores"
run cat /etc/passwd
run cat /etc/shadow
echo "[creds] ssh keys and known hosts"
run find / -maxdepth 4 -name id_rsa -type f
run cat "${HOME:-/root}/.ssh/known_hosts"
echo "[creds] secrets left in history and config"
run cat "${HOME:-/root}/.bash_history"
run grep -RIl --include=*.env password /etc /opt /home
echo "[creds] done"
