#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-cpu-local.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-gs-cpu-local-abi.c" \
  "$ROOT/pengujian/os/uji_x86_64_gs_cpu_local_abi_fase714.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE714_X86_64_GS_CPU_LOCAL_ABI_OK'
