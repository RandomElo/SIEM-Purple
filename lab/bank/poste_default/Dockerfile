# Poste: an ordinary Linux user workstation, watched by a host agent that logs
# process execution and outbound connections to /var/log/lab/poste/agent.jsonl.
# Build context is the lab root so the image can bundle the tested Python agent
# (lib/). Post-exploitation payloads live in /opt/postex and are launched with
# `docker compose exec`; they only ever reach the attacker box on the isolated
# lab network. All credentials here are fake, test-only.
# Poste: an ordinary Linux user workstation, watched by a host agent that logs
# process execution and outbound connections to /var/log/lab/poste/agent.jsonl.
FROM debian:12-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      bash \
      python3 \
      netcat-openbsd \
      curl \
      cron \
      procps \
      ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# A plain local user, as on a real workstation (fake password, lab-only).
RUN useradd -m -s /bin/bash victime && echo 'victime:victime123' | chpasswd

WORKDIR /opt/agent
COPY lib/__init__.py lib/host_telemetry.py lib/poste_agent.py /opt/agent/lib/
COPY bank/poste_default/agent.py /opt/agent/agent.py
COPY bank/poste_default/postex/ /opt/postex/
RUN chmod +x /opt/postex/*.sh

# The agent is the container's main process; scenarios are exec'd alongside it.
CMD ["python3", "/opt/agent/agent.py"]
