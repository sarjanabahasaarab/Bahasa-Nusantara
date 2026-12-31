#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/../.." && pwd)"
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -fno-omit-frame-pointer \
  "$root/pengujian/os/uji_native_context_switch_fase739.c" \
  "$root/src/runtime/os/arch/x86_64/native-context-switch.S" \
  -o "$tmp/uji-native-context-switch"
"$tmp/uji-native-context-switch"
echo "[LULUS] Native x86-64 cooperative context switch"
