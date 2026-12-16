#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)"
OUT="$ROOT/build/linux-webkit"
mkdir -p "$OUT"
cc -std=c11 -O2 -Wall -Wextra -Werror \
  "$ROOT/native/desktop/linux/verifikasi_ed25519.c" \
  "$ROOT/native/desktop/linux/verifikasi_manifest_paket.c" \
  "$ROOT/native/desktop/linux/uji_verifikasi_manifest_paket.c" \
  -o "$OUT/uji-manifest-paket" \
  $(pkg-config --cflags --libs json-glib-1.0 openssl)
"$OUT/uji-manifest-paket"
