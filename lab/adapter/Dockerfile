# Web log adapter: an nginx reverse proxy that fronts an external vulnerable
# image (DVWA, Juice Shop, ...) and writes its access log, in the "combined"
# format the SIEM parses, to the shared /var/log/lab/web/access.log. This is how
# an image-backed cible-web becomes observable (see lab/TODO.md, contracts/lab.md).
FROM nginx:1.27-alpine

# Only our own UPSTREAM_* variables get substituted into the template; nginx's
# runtime $variables ($host, $remote_addr, ...) are left untouched.
ENV NGINX_ENVSUBST_FILTER=UPSTREAM_

COPY default.conf.template /etc/nginx/templates/default.conf.template
# Runs before nginx starts: create the log dir on the mounted volume.
COPY 00-lab-logdir.sh /docker-entrypoint.d/00-lab-logdir.sh

EXPOSE 80
