# Shared file, change it only with everyone's agreement.

# dev: toolchain used by `make build`, `make test`, `make lint` (source is mounted).
FROM debian:bookworm-slim AS dev
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
       build-essential cmake git ca-certificates pkg-config \
       libpcap-dev libsqlite3-dev libcjson-dev \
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
       libpcap0.8 libsqlite3-0 libcjson1 libcap2-bin \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --system --no-create-home siem \
    && mkdir -p /var/lib/siem && chown siem /var/lib/siem
COPY --from=build /build/src/app/siem /usr/local/bin/siem
# Lets libpcap capture packets without running as root.
RUN setcap cap_net_raw,cap_net_admin+eip /usr/local/bin/siem
USER siem
ENTRYPOINT ["/usr/local/bin/siem"]
