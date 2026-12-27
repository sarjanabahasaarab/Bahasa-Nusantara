#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  "$ROOT/src/runtime/os/components/09-partition-block-device.c" \
  "$ROOT/src/runtime/os/components/20-gpt-partition-device.c" \
  "$ROOT/src/runtime/os/components/19-gpt-reader.c" \
  "$ROOT/pengujian/os/uji_gpt_reader_native.c" \
  -o "$BUILD/uji-gpt-reader"
"$BUILD/uji-gpt-reader"
