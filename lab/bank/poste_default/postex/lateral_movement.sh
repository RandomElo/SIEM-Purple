#!/usr/bin/env bash
# Post-exploitation: attempt to move laterally from the compromised poste to
# another host (here the attacker box, the only reachable host on the isolated
# lab network). Benign, lab-only: a single SSH attempt that is expected to fail.
# It spawns an ssh process and an outbound connection the host agent observes.
set -u
host="${1:-attaquant}"
port="${2:-22}"
user="${3:-root}"

echo "[lateral] ssh attempt to ${user}@${host}:${port}"
ssh \
  -o StrictHostKeyChecking=no \
  -o ConnectTimeout=3 \
  -o BatchMode=yes \
  -o PreferredAuthentications=publickey \
  -p "$port" "${user}@${host}" true 2>/dev/null || true
sleep 0.3
echo "[lateral] done"
