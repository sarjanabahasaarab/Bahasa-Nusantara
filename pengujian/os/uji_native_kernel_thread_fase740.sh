#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  "$root/src/runtime/os/scheduler/scheduler.c" \
  "$root/src/runtime/os/arch/x86_64/native-kernel-thread.c" \
  "$root/pengujian/os/uji_native_kernel_thread_fase740.c" \
  -o "$tmp/uji-native-kernel-thread"
"$tmp/uji-native-kernel-thread"
echo "[LULUS] Native kernel-thread context preparation and scheduler binding"
