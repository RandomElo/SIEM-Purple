#!/bin/sh
# Journal the SYN probes received by whichever target this sensor shares a
# network namespace with, and the data that target pushes back on its own
# (contracts/lab.md, "Capteurs réseau") : a SYN scan never completes the
# connection, so seeing the target answer with data right after a scan is
# what tells a version/service scan (nmap -sV) apart from a plain port scan
# (parser_tcpdump_data.c).
#   SENSOR_TARGET=cible-ssh /entrypoint.sh
set -e

target="${SENSOR_TARGET:?SENSOR_TARGET is required, e.g. cible-ssh}"
log_dir="/var/log/lab/net"
log_file="${log_dir}/${target}.log"

mkdir -p "$log_dir"
umask 022
touch "$log_file"

tcpdump -i eth0 -n -l -tt -Q in \
  'tcp[tcpflags] & (tcp-syn|tcp-ack) == tcp-syn' >>"$log_file" &
syn_pid=$!

tcpdump -i eth0 -n -l -tt -Q out \
  'tcp[tcpflags] & tcp-push != 0' >>"$log_file" &
data_pid=$!

trap 'kill "$syn_pid" "$data_pid" 2>/dev/null' TERM INT
wait "$syn_pid" "$data_pid"
