#!/usr/bin/env bash
# Full-chain integration test: builds the attacker, deploys a real SSH and a
# real web target, then runs EVERY registered attack against them and checks
# each one completes and writes its ground truth. Also checks that telemetry
# actually lands (auth.log / access.log).
#
# Needs Docker. Run it after any change to an attack, a payload or a target.
# Unlike ./run_tests.sh (offline, shimmed), this exercises the real chain.
set -euo pipefail
cd "$(dirname "$0")"
exec python3 integration_test.py "$@"
