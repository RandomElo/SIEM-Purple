# Network sensor: shares a target's network namespace (network_mode:
# service:<cible>, or --network container:<name> when the target is run
# directly - see lab/bin/deploy.sh) and journals the SYN probes it receives.
# It sees exactly the target's own incoming traffic, nothing more: no
# promiscuous mode, no host privilege (see contracts/lab.md, "Capteurs
# réseau").
FROM debian:12-slim
RUN apt-get update \
 && apt-get install -y --no-install-recommends tcpdump \
 && rm -rf /var/lib/apt/lists/*
COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh
ENTRYPOINT ["/entrypoint.sh"]
