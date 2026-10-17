#!/usr/bin/env bash
# Predefined web content scan (runs inside the attacker container).
# Requests a sizeable list of common sensitive paths; the misses pile up as
# 404s in the target's access.log, which is what a defender would see as a
# scan. Lab use only.
#
#   web_scan.sh <host> [port]
set -u
host="${1:?host}"
port="${2:-80}"
base="http://${host}:${port}"

paths="
/ /admin /administrator /admin/login /admin.php /login /login.php /wp-login.php
/wp-admin /phpmyadmin /pma /adminer.php /manager /dashboard /panel /console
/.git/config /.git/HEAD /.svn/entries /.env /.env.local /.htaccess /.htpasswd
/backup.zip /backup.tar.gz /backup.sql /db.sql /dump.sql /database.sql
/config.php /config.php.bak /config.inc.php /wp-config.php /wp-config.php.bak
/web.config /settings.php /phpinfo.php /info.php /server-status /server-info
/robots.txt /sitemap.xml /crossdomain.xml /readme.html /README.md /package.json
/composer.json /api /api/v1 /rest /graphql /actuator /metrics /status /health
/uploads /files /tmp /test /test.php /old /dev /staging /debug
"
for p in $paths; do
  curl -s -o /dev/null -w "%{http_code} ${p}\n" "${base}${p}" || true
done
echo "done: scanned ${base}"
