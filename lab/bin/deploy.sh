#!/usr/bin/env bash
# Deploy one target machine from the bank onto the isolated lab network.
#
#   ./bin/deploy.sh <machine>        # e.g. ./bin/deploy.sh ssh_weak_password
#   ./bin/machine_cli.py list        # see what the bank offers
#
# The machine's manifest says which lab service it plays (cible-ssh/web/poste);
# we build that service from the machine's directory in the bank.
set -euo pipefail
cd "$(dirname "$0")/.."

name="${1:-}"
if [ -z "$name" ]; then
  echo "usage: $0 <machine>   (list: ./bin/machine_cli.py list)" >&2
  exit 1
fi

# Resolve name -> service + build context (fails if the machine is unknown).
eval "$(python3 bin/machine_cli.py resolve "$name")"

# Make sure the shared network/volume exist (created automatically if missing).
./bin/ensure_shared.sh

if [ -n "${MACHINE_IMAGE:-}" ] && [ "$MACHINE_SERVICE" = "cible-web" ]; then
  # Web target from an existing bank (DVWA, Juice Shop, ...): the image logs in
  # its own format and place, so the SIEM can't see it directly. Run it behind
  # an nginx "log adapter" that answers as cible-web and writes a combined
  # access.log to the shared volume (contracts/lab.md). The real image sits on
  # an internal upstream alias the adapter proxies to.
  docker rm -f "lab-${MACHINE_SERVICE}" "lab-${MACHINE_SERVICE}-upstream" >/dev/null 2>&1 || true
  docker run -d --name "lab-${MACHINE_SERVICE}-upstream" \
    --network siem-purple-lab --network-alias "${MACHINE_SERVICE}-upstream" \
    "$MACHINE_IMAGE"
  docker build -t siem-purple-lab-adapter ./adapter
  docker run -d --name "lab-${MACHINE_SERVICE}" \
    --network siem-purple-lab --network-alias "$MACHINE_SERVICE" \
    -v siem-purple-lab-logs:/var/log/lab \
    -e "UPSTREAM_HOST=${MACHINE_SERVICE}-upstream" \
    -e "UPSTREAM_PORT=${MACHINE_PORT:-80}" \
    siem-purple-lab-adapter
elif [ -n "${MACHINE_IMAGE:-}" ]; then
  # Non-web image: run it directly on the lab network, aliased to its service
  # name so the attacker and scenarios reach it as usual.
  docker rm -f "lab-${MACHINE_SERVICE}" >/dev/null 2>&1 || true
  docker run -d --name "lab-${MACHINE_SERVICE}" \
    --network siem-purple-lab --network-alias "$MACHINE_SERVICE" \
    -v siem-purple-lab-logs:/var/log/lab \
    "$MACHINE_IMAGE"
else
  # Machine built from the bank's Dockerfile, through compose.
  case "$MACHINE_SERVICE" in
    cible-ssh) export SSH_BANK_DIR="$MACHINE_CONTEXT" ;;
    cible-web) export WEB_BANK_DIR="$MACHINE_CONTEXT" ;;
    # The poste image needs the lab's Python agent, so its build context is the
    # lab root (fixed in docker-compose.yml); a single poste machine for now.
    cible-poste) : ;;
    *)
      echo "no compose service wired for '$MACHINE_SERVICE' yet" >&2
      exit 1
      ;;
  esac
  docker compose up -d --build "$MACHINE_SERVICE"
fi

echo "deployed '$MACHINE_NAME' as $MACHINE_SERVICE on siem-purple-lab"
