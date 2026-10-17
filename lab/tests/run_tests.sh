#!/usr/bin/env bash
# Run the lab unit tests.
#
# The tests use only the Python standard library, so they run the same on the
# host or in a container. If python3 is missing on the host, fall back to a
# throwaway Python image (keeps with "nothing installed on the host").
set -euo pipefail
cd "$(dirname "$0")/.."

if command -v python3 >/dev/null 2>&1; then
  exec python3 -m unittest discover -s . -p "test_*.py" -t . "$@"
fi

exec docker run --rm -v "$PWD:/lab" -w /lab python:3.12-slim \
  python -m unittest discover -s . -p "test_*.py" -t .
