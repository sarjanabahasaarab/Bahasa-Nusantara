#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../../.." && pwd)"
OUT="$ROOT/build/linux-webkit"
mkdir -p "$OUT"
cc -std=c11 -O2 -Wall -Wextra -Werror "$ROOT/native/desktop/linux/verifikasi_ed25519.c" "$ROOT/native/desktop/linux/uji_verifikasi_ed25519.c" -o "$OUT/uji-ed25519" $(pkg-config --cflags --libs openssl)
"$OUT/uji-ed25519"
