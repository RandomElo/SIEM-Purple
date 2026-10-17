#!/usr/bin/env bash
# Scenario port_scan: TCP port scan from the attacker against cible-ssh.
# Thin wrapper; the orchestration lives in lib/scenario.py (tested).
#
#   ./scenarios/port_scan.sh
#   PORTS=1-1024 ./scenarios/port_scan.sh
set -euo pipefail
cd "$(dirname "$0")/.."
exec python3 bin/run_scenario.py port_scan
