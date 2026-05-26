# =============================================================================
# Multi-stage build — Clay/WASM curriculum CV
# Minimization philosophy (mirroring rust.Dockerfile):
#   - Builder: debian:bookworm-slim (smallest Debian with working apt + clang/lld)
#   - Runtime: busybox:musl (~4 MB compressed) — statically-linked busybox binary,
#     zero shell, zero package manager, only httpd needed.
#   - NO nginx (15 MB+), NO node, NO Alpine pkg overhead in runtime.
#   - COPY only the dist/ output; every build tool is discarded.
# Expected final image size: ~4–5 MB (busybox:musl base + WASM + static assets).
# =============================================================================

# -----------------------------------------------------------------------------
# Stage 1 — builder
# Compiles src/main.c → WebAssembly and assembles dist/ via build.sh.
# Uses --no-install-recommends to avoid pulling in man-pages, docs, etc.
# apt lists are deleted immediately to keep this layer lean (even though the
# builder stage is discarded, keeping layers small speeds up cache rebuilds).
# -----------------------------------------------------------------------------
FROM debian:bookworm-slim AS builder

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
        clang \
        lld \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app

# .dockerignore excludes .git, .planning, dist/, node_modules, Zone.Identifier
# files and heavy assets — only source files needed by build.sh are sent.
COPY . .

# Normaliza line endings: contributors no Windows com core.autocrlf=true geram
# CRLF no checkout, e dash (sh da Debian) explode em "set -eu" com Illegal option.
RUN sed -i 's/\r$//' build.sh

# build.sh: clang -Os --target=wasm32 -nostdlib ... → dist/index.wasm
# also copies web/index.html, assets/eu.png (and optional web/assets/bg.webp)
RUN sh build.sh

# -----------------------------------------------------------------------------
# Stage 2 — runtime
#
# busybox:musl is the official Docker Hub image built from BusyBox compiled
# against musl libc (fully static). It weighs ~4 MB compressed and ships a
# single /bin/busybox binary that includes httpd.
#
# Why busybox:musl over alternatives:
#   • scratch + custom busybox (~154 KB): requires a 3rd Alpine builder stage
#     just to compile busybox — extra complexity; net saving < 4 MB when the
#     WASM payload itself is already several hundred KB.
#   • nginx:alpine (~15 MB): 3–4× larger, unnecessary for pure static files.
#   • distroless/static: no httpd; would need a Go/Rust static server binary.
#   • busybox:musl: official, maintained, no compilation needed, ~4 MB total.
#
# busybox httpd flags:
#   -f  foreground (container exits if omitted)
#   -v  access logs to stdout (visible via docker logs)
#   -p  port
#   -h  document root
# -----------------------------------------------------------------------------
FROM busybox:musl AS runtime

# Copy only the assembled static output — no build tools, no source code
COPY --from=builder /app/dist /www

EXPOSE 8080
CMD ["busybox", "httpd", "-f", "-v", "-p", "8080", "-h", "/www"]

# -----------------------------------------------------------------------------
# Stage "dev" — ambiente de desenvolvimento com HOT-RELOAD (NÃO é a imagem final).
# Usado via `docker compose --profile dev up dev`. Faz bind-mount do código-fonte,
# recompila o WASM automaticamente ao salvar (inotify) e serve em :8080.
# (Para uma app compilada em WASM, "hot reload" = recompilar + servir; basta
#  atualizar o navegador após salvar.)
# -----------------------------------------------------------------------------
FROM debian:bookworm-slim AS dev

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
        clang lld python3 inotify-tools \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
EXPOSE 8080

# Build inicial, sobe o servidor estático e fica observando mudanças para rebuildar.
# --directory dist resolve o caminho a cada request (sobrevive ao rm -rf/mkdir do build.sh).
CMD ["sh", "-c", "sh build.sh && python3 -m http.server 8080 --bind 0.0.0.0 --directory dist & while inotifywait -r -q -e modify,create,delete,move src web assets build.sh; do echo '[dev] mudanca detectada, recompilando...'; sh build.sh; done"]
