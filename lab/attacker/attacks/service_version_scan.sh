#!/usr/bin/env bash
# Predefined service/version scan (runs inside the attacker container).
# Lab use only, isolated network.
#
#   service_version_scan.sh <host> [ports]
set -u
host="${1:?host}"
ports="${2:-1-1024}"

nmap -Pn -T4 -sV -p "$ports" "$host" || true
echo "done: service scan of ${host} ports ${ports}"
