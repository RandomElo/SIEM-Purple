# Attacker box: launches the predefined scenarios. Observes nothing.
# Tools are installed at build time (default bridge has Internet); at runtime
# it sits on the internal siem-purple-lab network with no outside access.
FROM debian:12-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      sshpass openssh-client nmap curl ca-certificates \
 && rm -rf /var/lib/apt/lists/*

COPY attacks/ /opt/attacks/
RUN chmod +x /opt/attacks/*.sh

# Stay alive; scenarios are launched with `docker compose exec`.
CMD ["sleep", "infinity"]
