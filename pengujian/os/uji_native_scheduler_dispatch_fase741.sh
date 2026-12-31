#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic   "$root/src/runtime/os/scheduler/scheduler.c" "$root/src/runtime/os/arch/x86_64/native-kernel-thread.c"   "$root/src/runtime/os/arch/x86_64/native-context-switch.S"   "$root/src/runtime/os/arch/x86_64/native-scheduler-dispatch.c"   "$root/pengujian/os/uji_native_scheduler_dispatch_fase741.c"   -o "$tmp/uji-native-scheduler-dispatch"
"$tmp/uji-native-scheduler-dispatch"
echo "[LULUS] Scheduler-driven x86-64 context handoff"
