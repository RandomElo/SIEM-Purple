# Attacker box: launches the predefined scenarios. Observes nothing.
# Tools are installed at build time (default bridge has Internet); at runtime
# it sits on the internal siem-purple-lab network with no outside access.
FROM debian:12-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      sshpass openssh-client nmap curl ca-certificates python3 gobuster \
 && rm -rf /var/lib/apt/lists/*

COPY attacks/ /opt/attacks/
COPY wordlists/ /opt/wordlists/
COPY sink.py /opt/sink.py
RUN chmod +x /opt/attacks/*.sh

# Run the C2 sink (listens for the poste's connect-backs) as the main process;
# scenarios are launched alongside it with `docker compose exec`.
CMD ["python3", "/opt/sink.py"]
