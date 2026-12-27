#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_multiboot2_module_fase648.c" \
 "$ROOT/src/runtime/os/components/09-multiboot2-module.c" \
 -o "$BUILD/uji-mb2-module"
"$BUILD/uji-mb2-module"
