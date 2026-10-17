#!/usr/bin/env bash
# Post-exploitation: covering tracks on the compromised poste. Benign, lab-only:
# the tampering runs against a throwaway workspace, never the real system logs,
# but uses the same tools an attacker would (truncate, shred, touch, rm). Each
# is a short-lived process the host agent should observe (new_process). Small
# sleeps keep them observable.
set -u

run() {
  "$@" || true
  sleep 0.3
}

work="$(mktemp -d)"
printf 'fake log line\n%.0s' {1..5} > "${work}/fake.log"
: > "${work}/.bash_history"

echo "[evasion] clearing shell history"
run truncate -s 0 "${work}/.bash_history"
echo "[evasion] wiping and backdating a log"
run shred -u "${work}/fake.log"
run touch -d '2020-01-01 00:00:00' "${work}/.bash_history"
run rm -rf "${work}"
echo "[evasion] done"
