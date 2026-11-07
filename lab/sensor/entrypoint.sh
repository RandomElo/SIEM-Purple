#!/bin/sh
# Journal the SYN probes received by whichever target this sensor shares a
# network namespace with (contracts/lab.md, "Capteurs réseau").
#   SENSOR_TARGET=cible-ssh /entrypoint.sh
set -e

target="${SENSOR_TARGET:?SENSOR_TARGET is required, e.g. cible-ssh}"
log_dir="/var/log/lab/net"
log_file="${log_dir}/${target}.log"

mkdir -p "$log_dir"
umask 022
touch "$log_file"

exec tcpdump -i eth0 -n -l -tt -Q in \
  'tcp[tcpflags] & (tcp-syn|tcp-ack) == tcp-syn' >>"$log_file"
