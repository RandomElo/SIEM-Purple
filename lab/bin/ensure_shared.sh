#!/usr/bin/env bash
# Create the shared lab network and log volume if they don't exist yet.
# Same effect as `make lab-shared`, so the lab works without a manual setup
# step. Idempotent: safe to call before every deploy or scenario.
set -eu
docker network inspect siem-purple-lab >/dev/null 2>&1 \
  || docker network create --internal siem-purple-lab >/dev/null
docker volume inspect siem-purple-lab-logs >/dev/null 2>&1 \
  || docker volume create siem-purple-lab-logs >/dev/null
