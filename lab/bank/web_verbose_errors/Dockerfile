# Target: nginx leaking its version, a .env and backups, with a mis-scoped
# alias. DELIBERATELY insecure, for the isolated lab only.
FROM nginx:1.27-alpine

COPY default.conf /etc/nginx/conf.d/default.conf
# Runs before nginx starts: create the log dir on the mounted volume.
COPY 00-lab-logdir.sh /docker-entrypoint.d/00-lab-logdir.sh

RUN mkdir -p /usr/share/nginx/html \
 && echo '<h1>Portail</h1>' > /usr/share/nginx/html/index.html \
 && printf 'DB_PASSWORD=change-me-fake\nAPI_KEY=fake-demo-key\n' > /usr/share/nginx/html/.env \
 && echo 'fake backup content' > /usr/share/nginx/html/backup.zip

EXPOSE 80
