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

# Redeploys the network sensor for a container run directly with `docker run`
# (not through compose, which wires capteur-ssh/capteur-web itself): shares
# $1's network namespace and journals its SYN probes (contracts/lab.md,
# "Capteurs réseau"). $2 is the service name (cible-ssh/cible-web), used to
# name the log file the SIEM reads.
deploy_sensor_for() {
  local container="$1" service="$2"
  docker rm -f "${container}-sensor" >/dev/null 2>&1 || true
  docker build -t siem-purple-lab-sensor ./sensor
  docker run -d --name "${container}-sensor" \
    --network "container:${container}" \
    -v siem-purple-lab-logs:/var/log/lab \
    -e "SENSOR_TARGET=${service}" \
    siem-purple-lab-sensor
}

if [ -n "${MACHINE_IMAGE:-}" ] && [ "$MACHINE_SERVICE" = "cible-web" ]; then
  # Web target from an existing bank (DVWA, Juice Shop, ...): the image logs in
  # its own format and place, so the SIEM can't see it directly. Run it behind
  # an nginx "log adapter" that answers as cible-web and writes a combined
  # access.log to the shared volume (contracts/lab.md). The real image sits on
  # an internal upstream alias the adapter proxies to.
  db="lab-${MACHINE_SERVICE}-db"
  docker rm -f "lab-${MACHINE_SERVICE}" "lab-${MACHINE_SERVICE}-upstream" "$db" >/dev/null 2>&1 || true

  # Some images need a companion database (e.g. DVNA needs MySQL). Start it on an
  # internal "<service>-db" alias, then wait until it answers before the app.
  if [ -n "${MACHINE_DB_IMAGE:-}" ]; then
    db_env=(); for kv in ${MACHINE_DB_ENV:-}; do db_env+=(-e "$kv"); done
    docker run -d --name "$db" \
      --network siem-purple-lab --network-alias "${MACHINE_SERVICE}-db" \
      "${db_env[@]}" "$MACHINE_DB_IMAGE"
    echo "attente de la base ${MACHINE_SERVICE}-db..."
    for _ in $(seq 1 60); do
      if docker exec "$db" sh -c 'mysqladmin ping -h 127.0.0.1 --silent' >/dev/null 2>&1; then break; fi
      sleep 2
    done
  fi

  # Environment passed to the app image (DB connection settings, ...).
  app_env=(); for kv in ${MACHINE_ENV:-}; do app_env+=(-e "$kv"); done
  docker run -d --name "lab-${MACHINE_SERVICE}-upstream" \
    --network siem-purple-lab --network-alias "${MACHINE_SERVICE}-upstream" \
    "${app_env[@]}" "$MACHINE_IMAGE"
  docker build -t siem-purple-lab-adapter ./adapter
  docker run -d --name "lab-${MACHINE_SERVICE}" \
    --network siem-purple-lab --network-alias "$MACHINE_SERVICE" \
    -v siem-purple-lab-logs:/var/log/lab \
    -e "UPSTREAM_HOST=${MACHINE_SERVICE}-upstream" \
    -e "UPSTREAM_PORT=${MACHINE_PORT:-80}" \
    siem-purple-lab-adapter
  deploy_sensor_for "lab-${MACHINE_SERVICE}" "$MACHINE_SERVICE"
elif [ -n "${MACHINE_IMAGE:-}" ]; then
  # Non-web image: run it directly on the lab network, aliased to its service
  # name so the attacker and scenarios reach it as usual.
  docker rm -f "lab-${MACHINE_SERVICE}" >/dev/null 2>&1 || true
  docker run -d --name "lab-${MACHINE_SERVICE}" \
    --network siem-purple-lab --network-alias "$MACHINE_SERVICE" \
    -v siem-purple-lab-logs:/var/log/lab \
    "$MACHINE_IMAGE"
  deploy_sensor_for "lab-${MACHINE_SERVICE}" "$MACHINE_SERVICE"
else
  # Machine built from the bank's Dockerfile, through compose.
  case "$MACHINE_SERVICE" in
    cible-ssh) export SSH_BANK_DIR="$MACHINE_CONTEXT"; sensor="capteur-ssh" ;;
    cible-web) export WEB_BANK_DIR="$MACHINE_CONTEXT"; sensor="capteur-web" ;;
    # The poste image needs the lab's Python agent, so its build context is the
    # lab root (fixed in docker-compose.yml); a single poste machine for now.
    # Not scanned by any scenario today, so it has no network sensor.
    cible-poste) sensor="" ;;
    *)
      echo "no compose service wired for '$MACHINE_SERVICE' yet" >&2
      exit 1
      ;;
  esac
  # shellcheck disable=SC2086 # $sensor is deliberately word-split (or empty).
  docker compose up -d --build "$MACHINE_SERVICE" $sensor
fi

echo "deployed '$MACHINE_NAME' as $MACHINE_SERVICE on siem-purple-lab"
