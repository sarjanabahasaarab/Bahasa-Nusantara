#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-cpu-local.c" \
  "$ROOT/pengujian/os/uji_x86_64_syscall_cpu_local_fase713.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE713_X86_64_SYSCALL_CPU_LOCAL_OK'
