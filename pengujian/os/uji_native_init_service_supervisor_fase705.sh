#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/src/runtime/os/userland/init/init.c" \
 "$ROOT/src/runtime/os/userland/init/boot.c" \
 "$ROOT/pengujian/os/uji_native_init_service_supervisor_fase705.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE705_NATIVE_INIT_SUPERVISOR_OK'
