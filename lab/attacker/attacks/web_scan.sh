#!/usr/bin/env bash
# Predefined web content scan (runs inside the attacker container).
# Requests a list of common paths; the misses pile up as 404s in the target's
# access.log, which is what a defender would see as a scan. Lab use only.
#
#   web_scan.sh <host> [port]
set -u
host="${1:?host}"
port="${2:-80}"
base="http://${host}:${port}"

paths="/ /admin /login /.git/config /backup.zip /robots.txt /config.php /phpinfo.php /.env /server-status"
for p in $paths; do
  curl -s -o /dev/null -w "%{http_code} ${p}\n" "${base}${p}" || true
done
echo "done: scanned ${base}"
