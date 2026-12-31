#!/usr/bin/env sh
set -eu
ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/../.." && pwd)
OUT=$(mktemp)
trap 'rm -f "$OUT"' EXIT HUP INT TERM
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I"$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/native-syscall-entry-frame.c" \
  "$ROOT/pengujian/os/uji_x86_64_syscall_entry_frame_fase717.c" -o "$OUT"
"$OUT"
printf '%s\n' 'PHASE717_X86_64_SYSCALL_ENTRY_FRAME_OK'
