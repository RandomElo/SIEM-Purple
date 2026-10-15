#!/usr/bin/env bash
# Predefined TCP port scan (runs inside the attacker container).
# Lab use only, on the isolated network.
#
#   port_scan.sh <host> [ports]
set -u
host="${1:?host}"
ports="${2:-1-1024}"

nmap -Pn -T4 -p "$ports" "$host" || true
echo "done: scanned ${host} ports ${ports}"
