#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT"/src/runtime/os/components/*.c \
  "$ROOT/src/runtime/os/network/ipv4.c" \
  "$ROOT/pengujian/os/uji_20_komponen_native.c" \
  -o "$BUILD/uji-20-komponen"
"$BUILD/uji-20-komponen"

"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/19-gpt-reader.c" \
  "$ROOT/pengujian/os/uji_gpt_reader_native.c" \
  -o "$BUILD/uji-gpt-reader"
"$BUILD/uji-gpt-reader"

"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/04-scheduler.c" \
  "$ROOT/pengujian/os/uji_scheduler_lifecycle_native.c" \
  -o "$BUILD/uji-scheduler-lifecycle"
"$BUILD/uji-scheduler-lifecycle"

"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/components/08-block-range.c" \
  "$ROOT/pengujian/os/uji_block_device_io_native.c" \
  -o "$BUILD/uji-block-device-io"
"$BUILD/uji-block-device-io"
