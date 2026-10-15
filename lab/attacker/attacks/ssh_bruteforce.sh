#!/usr/bin/env bash
# Predefined SSH credential-guessing burst (runs inside the attacker container).
#
# Tries a series of deliberately wrong passwords so every attempt fails and
# shows up in the target's auth.log. Lab use only, on the isolated network.
#
#   ssh_bruteforce.sh <host> <port> <user> [attempts]
set -u
host="${1:?host}"
port="${2:?port}"
user="${3:?user}"
attempts="${4:-20}"

for i in $(seq 1 "$attempts"); do
  sshpass -p "wrong-${i}" ssh \
    -o StrictHostKeyChecking=no \
    -o ConnectTimeout=3 \
    -o PreferredAuthentications=password \
    -o PubkeyAuthentication=no \
    -p "$port" "${user}@${host}" true 2>/dev/null || true
done
echo "done: ${attempts} failed login attempts against ${host}:${port}"
