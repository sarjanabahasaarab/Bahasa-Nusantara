#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 "$ROOT/src/runtime/os/arch/x86_64/ring3-cpu-binding.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-syscall-cpu-local.c" \
 "$ROOT/src/runtime/os/arch/x86_64/native-syscall-gs-cpu-local-abi.c" \
 "$ROOT/pengujian/os/uji_ring3_cpu_binding_fase735.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE735_RING3_CPU_BINDING_OK'
