# Shared file, change it only with everyone's agreement.

# dev: toolchain used by `make build`, `make test`, `make lint` (source is mounted).
FROM debian:bookworm-slim AS dev
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       build-essential cmake git ca-certificates pkg-config \
       libsqlite3-dev libcjson-dev \
       clang-format clang-tidy \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src/backend

# build: release binary, without sanitizers or tests.
FROM dev AS build
COPY . .
RUN cmake -S . -B /build -DCMAKE_BUILD_TYPE=Release -DSIEM_SANITIZE=OFF -DSIEM_BUILD_TESTS=OFF \
    && cmake --build /build -j

# runtime: minimal image that runs the SIEM as a non-root user.
FROM debian:bookworm-slim AS runtime
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       libsqlite3-0 libcjson1 \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --no-create-home siem \
    && mkdir -p /var/lib/siem && chown siem /var/lib/siem
COPY --from=build /build/src/app/siem /usr/local/bin/siem
# Regles de signature en donnees (JSON), editables sans recompiler ni
# reconstruire l'image : detection_load_rules() les lit au demarrage
# (SIEM_RULES_DIR, defaut /etc/siem/rules, backend/src/detection/CLAUDE.md).
COPY --chown=siem rules/ /etc/siem/rules/
USER siem
ENTRYPOINT ["/usr/local/bin/siem"]
