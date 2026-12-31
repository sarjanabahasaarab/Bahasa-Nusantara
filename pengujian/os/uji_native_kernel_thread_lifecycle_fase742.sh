#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic   "$root/src/runtime/os/scheduler/scheduler.c"   "$root/src/runtime/os/arch/x86_64/native-kernel-thread-lifecycle.c"   "$root/pengujian/os/uji_native_kernel_thread_lifecycle_fase742.c"   -o "$tmp/uji-native-kernel-thread-lifecycle"
"$tmp/uji-native-kernel-thread-lifecycle"
echo "[LULUS] Safe native kernel-thread termination and reaping"
