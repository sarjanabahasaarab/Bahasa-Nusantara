#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/src/runtime/os/arch/x86_64/ring3-launch-preflight.c" \
 "$ROOT/pengujian/os/uji_ring3_launch_preflight_fase734.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE734_RING3_LAUNCH_PREFLIGHT_OK'
