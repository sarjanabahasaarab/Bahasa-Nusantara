#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/process" -I"$ROOT/src/runtime/os/scheduler" \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/process/process.c" \
  "$ROOT/src/runtime/os/scheduler/scheduler.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-process-context.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-user-page-validation.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-paged-user-copy.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-cpu-local.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-gs-cpu-local-abi.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-dispatcher.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-gs-dispatch-bridge.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-c-adapter.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-packet-slot.c" \
  "$ROOT/pengujian/os/uji_x86_64_syscall_c_adapter_fase718.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE722_X86_64_SYSCALL_PACKET_SLOT_DISPATCH_OK'
