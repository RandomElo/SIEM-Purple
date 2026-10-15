# Target: nginx with directory listing and exposed sensitive paths.
# DELIBERATELY insecure, for the isolated lab only.
FROM nginx:1.27-alpine

COPY default.conf /etc/nginx/conf.d/default.conf
# Runs before nginx starts: create the log dir on the mounted volume.
COPY 00-lab-logdir.sh /docker-entrypoint.d/00-lab-logdir.sh

# Some content plus a fake, exposed .git/ directory to make scans interesting.
RUN mkdir -p /usr/share/nginx/html/.git \
 && echo '<h1>Intranet</h1>' > /usr/share/nginx/html/index.html \
 && printf '[core]\n\trepositoryformatversion = 0\n' > /usr/share/nginx/html/.git/config

EXPOSE 80
