FROM node:22-bookworm-slim AS native
RUN apt-get update && apt-get install -y --no-install-recommends gcc libc6-dev \
  && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY native/memfd-exec.c /src/memfd-exec.c
RUN gcc -O2 -Wall -Wextra -o /memfd-exec /src/memfd-exec.c

FROM node:22-bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends openssl ca-certificates \
  && rm -rf /var/lib/apt/lists/* \
  && useradd --system --home /app --shell /usr/sbin/nologin alder
WORKDIR /app
COPY package.json /app/package.json
COPY server.js /app/server.js
COPY public /app/public
COPY dist/SHA256SUMS /app/dist/SHA256SUMS
COPY --from=native /memfd-exec /app/dist/memfd-exec
RUN chmod 755 /app/dist/memfd-exec && chown -R alder:alder /app
USER alder
ENV NODE_PROCESS_NAME=alderstack \
    PORT=8080 \
    MODE=paas \
    ENABLE_REALITY=0 \
    MEMFD=1 \
    MEMFD_HELPER=/app/dist/memfd-exec
EXPOSE 8080
HEALTHCHECK --interval=30s --timeout=3s --start-period=10s CMD node -e "fetch('http://127.0.0.1:'+(process.env.PORT||8080)+'/healthz').then(r=>process.exit(r.ok?0:1)).catch(()=>process.exit(1))"
CMD ["node", "server.js"]
