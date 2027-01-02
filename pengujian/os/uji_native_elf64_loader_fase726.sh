#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  "$ROOT/src/runtime/os/arch/x86_64/native-elf64-loader.c" \
  "$ROOT/pengujian/os/uji_native_elf64_loader_fase726.c" \
  -o "$TMP/test-loader"
"$TMP/test-loader"
