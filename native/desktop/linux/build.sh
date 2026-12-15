#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)"
OUT="$ROOT/build/linux-webkit"
mkdir -p "$OUT"
cc -std=c11 -O2 -Wall -Wextra -Wno-deprecated-declarations \
  "$ROOT/native/desktop/linux/nusantara_webkit_host.c" \
  "$ROOT/native/desktop/linux/verifikasi_ed25519.c" \
  "$ROOT/native/desktop/linux/verifikasi_manifest_paket.c" \
  -o "$OUT/nusantara-webkit-host" \
  $(pkg-config --cflags --libs gtk+-3.0 webkit2gtk-4.1 json-glib-1.0 openssl) -lm
printf '%s\n' "$OUT/nusantara-webkit-host"
