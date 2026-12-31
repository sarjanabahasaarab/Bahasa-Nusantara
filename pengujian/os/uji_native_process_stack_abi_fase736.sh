#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/src/runtime/os/arch/x86_64/native-process-stack-abi.c" \
 "$ROOT/pengujian/os/uji_native_process_stack_abi_fase736.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE736_SYSV_PROCESS_STACK_ABI_OK'
