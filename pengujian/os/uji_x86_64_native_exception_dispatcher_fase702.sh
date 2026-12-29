#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 "$ROOT/src/runtime/os/arch/x86_64/native-exception-dispatcher.c" "$ROOT/pengujian/os/uji_x86_64_native_exception_dispatcher_fase702.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE702_NATIVE_EXCEPTION_DISPATCHER_OK'
