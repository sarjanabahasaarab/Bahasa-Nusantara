#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  "$root/src/runtime/os/scheduler/scheduler.c" \
  "$root/src/runtime/os/arch/x86_64/native-context-switch.S" \
  "$root/src/runtime/os/arch/x86_64/native-kernel-thread.c" \
  "$root/src/runtime/os/arch/x86_64/native-tss-scheduler-handoff.c" \
  "$root/pengujian/os/uji_native_tss_scheduler_handoff_fase743.c" \
  -o "$tmp/uji-native-tss-scheduler-handoff"
"$tmp/uji-native-tss-scheduler-handoff"
echo "[LULUS] TSS RSP0 update precedes native context handoff"
