#!/usr/bin/env bash
# Directory and file enumeration with gobuster (runs inside the attacker box).
#
# Brute-forces a short list of common paths against the target. Every request,
# hit or miss, lands in the target's access.log: a dense burst of 404s on known
# wordlist paths is exactly what a defender sees as content discovery. Lab use
# only, on the isolated network.
#
#   dir_enum.sh <host> [port] [wordlist]
set -u
host="${1:?host}"
port="${2:-80}"
wordlist="${3:-/opt/wordlists/common.txt}"
base="http://${host}:${port}"

# -q quiet (no banner), --no-progress keeps the run log readable, -t limits
# concurrency so the burst stays on the isolated lab network.
gobuster dir -u "$base" -w "$wordlist" -q --no-progress -t 10 || true

echo "done: dir_enum against ${base}"
