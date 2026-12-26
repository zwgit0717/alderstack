# Alderstack

Lightweight workflow runtime and API gateway.

## Run

```sh
MASTER_KEY=$(openssl rand -hex 32) SUB_TOKEN=change-me node server.js
```

Or with Docker:

```sh
docker run -p 8080:8080 -e MASTER_KEY=... -e SUB_TOKEN=... ghcr.io/zwgit0717/alderstack:latest
```

Configuration is via environment variables; see `.env.example`.
