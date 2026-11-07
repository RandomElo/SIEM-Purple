# Poste: an ordinary Linux user workstation, watched by a host agent that logs
# process execution and outbound connections to /var/log/lab/poste/agent.jsonl.
# Build context is the lab root so the image can bundle the tested Python agent
# (lib/). Post-exploitation payloads live in /opt/postex and are launched with
# `docker compose exec`; they only ever reach the attacker box on the isolated
# lab network. All credentials here are fake, test-only.
#
# Every exec in the container is also reported to the agent immediately, via
# a tiny LD_PRELOAD hook (exec_hook.c): the poll alone misses most
# short-lived commands (contracts/lab.md).

# hook: compiled separately so the final image needs no compiler.
FROM debian:12-slim AS hook
RUN apt-get update \
 && apt-get install -y --no-install-recommends gcc libc6-dev \
 && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY bank/poste_default/exec_hook.c bank/poste_default/exec_hook_format.c \
     bank/poste_default/exec_hook_format.h /src/
RUN mkdir -p /out \
 && gcc -std=c11 -Wall -Wextra -Werror -shared -fPIC -O2 \
      -o /out/libposte_exec.so exec_hook.c exec_hook_format.c -ldl

FROM debian:12-slim

RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      bash \
      python3 \
      netcat-openbsd \
      curl \
      cron \
      procps \
      iproute2 \
      openssh-client \
      ca-certificates \
 && rm -rf /var/lib/apt/lists/*

# A plain local user, as on a real workstation (fake password, lab-only).
RUN useradd -m -s /bin/bash victime && echo 'victime:victime123' | chpasswd

COPY --from=hook /out/libposte_exec.so /usr/local/lib/libposte_exec.so
RUN echo /usr/local/lib/libposte_exec.so > /etc/ld.so.preload

WORKDIR /opt/agent
COPY lib/__init__.py lib/host_telemetry.py lib/poste_agent.py /opt/agent/lib/
COPY bank/poste_default/agent.py /opt/agent/agent.py
COPY bank/poste_default/postex/ /opt/postex/
RUN chmod +x /opt/postex/*.sh

# The agent is the container's main process; scenarios are exec'd alongside it.
CMD ["python3", "/opt/agent/agent.py"]
