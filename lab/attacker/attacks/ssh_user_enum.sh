#!/usr/bin/env bash
# Predefined SSH username probing (runs inside the attacker container).
# Tries to log in as a list of common usernames; the attempts fail and land in
# the target's auth.log, which is what enumeration looks like to a defender.
# Lab use only, isolated network.
#
#   ssh_user_enum.sh <host> [port]
set -u
host="${1:?host}"
port="${2:-22}"

for user in root admin test user oracle postgres deploy git ubuntu backup; do
  sshpass -p "x" ssh \
    -o StrictHostKeyChecking=no -o ConnectTimeout=3 \
    -o PreferredAuthentications=password -o PubkeyAuthentication=no \
    -p "$port" "${user}@${host}" true 2>/dev/null || true
done
echo "done: probed common usernames on ${host}:${port}"
