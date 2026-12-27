FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates cmake make g++ \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY CMakeLists.txt .
COPY src src
RUN cmake -S . -B build && cmake --build build -j2

FROM debian:bookworm-slim AS base
RUN mkdir /data && chown 10001:10001 /data
WORKDIR /data
USER 10001:10001
EXPOSE 8080

FROM base AS store
COPY --from=build /app/build/store /usr/local/bin/
CMD ["store"]

FROM base AS analyze
COPY --from=build /app/build/analyze /usr/local/bin/
CMD ["analyze"]

FROM base AS gateway
COPY --from=build /app/build/gateway /usr/local/bin/
CMD ["gateway"]
