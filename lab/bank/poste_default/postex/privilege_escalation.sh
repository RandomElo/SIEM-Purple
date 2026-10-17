#!/usr/bin/env bash
# Post-exploitation: looking for a way up to root on the compromised poste.
# Benign, lab-only: read-only enumeration of SUID binaries and sudo rights, no
# actual escalation. Each is a short-lived process the host agent should observe
# (new_process telemetry). Small sleeps keep them observable.
set -u

run() {
  "$@" || true
  sleep 0.3
}

echo "[privesc] current rights"
run id
run sudo -n -l
echo "[privesc] suid binaries"
run find / -maxdepth 4 -perm -4000 -type f
echo "[privesc] sudoers and cron"
run cat /etc/sudoers
run ls -la /etc/cron.d
echo "[privesc] done"
