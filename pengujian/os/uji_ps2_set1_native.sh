#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/11-ps2-set1.c" \
  "$ROOT/pengujian/os/uji_ps2_set1_native.c" \
  -o "$BUILD/uji-ps2-set1"
"$BUILD/uji-ps2-set1"
