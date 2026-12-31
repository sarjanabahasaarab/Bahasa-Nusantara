#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/process" \
  -I"$ROOT/src/runtime/os/scheduler" \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/process/process.c" \
  "$ROOT/src/runtime/os/scheduler/scheduler.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-process-context.c" \
  "$ROOT/pengujian/os/uji_x86_64_syscall_process_context_fase710.c" \
  -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE710_NATIVE_SYSCALL_PROCESS_CONTEXT_OK'
