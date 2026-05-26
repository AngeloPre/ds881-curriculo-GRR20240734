#!/bin/sh
# Compila a UI Clay (src/main.c) para WebAssembly com clang puro (sem Emscripten)
# e monta um diretório dist/ estático e autocontido, pronto para servir/GitHub Pages.
set -eu

ROOT="$(cd "$(dirname "$0")" && pwd)"
OUT="$ROOT/dist"

rm -rf "$OUT"
mkdir -p "$OUT/assets"

# --- WASM ------------------------------------------------------------------
clang \
  -Os \
  -DCLAY_WASM \
  -mbulk-memory \
  --target=wasm32 \
  -nostdlib \
  -Wl,--strip-all \
  -Wl,--no-entry \
  -Wl,--export=__heap_base \
  -Wl,--export=ACTIVE_RENDERER_INDEX \
  -Wl,--export=Clay_Initialize \
  -Wl,--export=Clay_MinMemorySize \
  -Wl,--export=Clay_CreateArenaWithCapacityAndMemory \
  -Wl,--export=Clay_PointerOver \
  -Wl,--initial-memory=6553600 \
  -o "$OUT/index.wasm" \
  "$ROOT/src/main.c"

# --- Assets estáticos ------------------------------------------------------
cp "$ROOT/web/index.html" "$OUT/index.html"
cp "$ROOT/assets/eu.png"  "$OUT/assets/eu.png"
# fundo decorativo opcional (otimizado)
if [ -f "$ROOT/web/assets/bg.webp" ]; then
  cp "$ROOT/web/assets/bg.webp" "$OUT/assets/bg.webp"
fi

# --- Pré-compressão gzip ---------------------------------------------------
# busybox httpd (FEATURE_HTTPD_GZIP, habilitado na imagem oficial busybox:musl)
# serve <file>.gz com Content-Encoding: gzip quando o cliente envia
# Accept-Encoding: gzip; senão entrega o raw. Só comprimimos HTML+WASM:
# PNG/WebP já são formatos comprimidos, re-comprimir só piora.
gzip -9 -k -f "$OUT/index.html"
gzip -9 -k -f "$OUT/index.wasm"

echo "Build OK -> $OUT"
ls -la "$OUT" "$OUT/assets"
