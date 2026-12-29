#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/arch/x86_64" \
 "$ROOT/pengujian/os/uji_x86_64_elf64_loader_fase693.c" \
 "$ROOT/src/runtime/os/arch/x86_64/elf64-loader.c" -o "$BUILD/test"
"$BUILD/test"
