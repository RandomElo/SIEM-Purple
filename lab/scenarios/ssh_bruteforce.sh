#!/usr/bin/env bash
# Scenario ssh_bruteforce: burst of failed SSH logins against cible-ssh.
# Thin wrapper; the orchestration lives in lib/scenario.py (tested).
#
#   ./scenarios/ssh_bruteforce.sh
#   ATTEMPTS=50 ./scenarios/ssh_bruteforce.sh
set -euo pipefail
cd "$(dirname "$0")/.."
exec python3 bin/run_scenario.py ssh_bruteforce
