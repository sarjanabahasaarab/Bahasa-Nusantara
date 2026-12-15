#!/bin/sh
set -eu
ROOT="$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)"
OUT="$(mktemp)"
trap 'rm -f "$OUT"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror \
  "$ROOT/native/desktop/linux/websocket_outbox_sqlite.c" \
  "$ROOT/pengujian/desktop/uji_websocket_outbox_sqlite_fase484.c" \
  -I"$ROOT/native/desktop/linux" -lsqlite3 -o "$OUT"
"$OUT"
