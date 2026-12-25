#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/11-hid-key.c" \
  "$ROOT/pengujian/os/uji_hid_key_queue_native.c" \
  -o "$BUILD/uji-hid-key-queue"
"$BUILD/uji-hid-key-queue"
