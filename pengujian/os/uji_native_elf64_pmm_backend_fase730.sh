#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
cc -std=c11 -O2 -Wall -Wextra -Werror -pedantic \
  "$ROOT/src/runtime/os/arch/x86_64/native-elf64-loader.c" \
  "$ROOT/src/runtime/os/arch/x86_64/native-elf64-pmm-backend.c" \
  "$ROOT/src/runtime/os/arch/x86_64/x86-page-table.c" \
  "$ROOT/pengujian/os/uji_native_elf64_pmm_backend_fase730.c" \
  -o "$TMP/test-elf64-pmm"
"$TMP/test-elf64-pmm"
