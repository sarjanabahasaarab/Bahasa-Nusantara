#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  "$ROOT/src/runtime/os/components/09-partition-block-device.c" \
  "$ROOT/src/runtime/os/components/19-gpt-reader.c" \
  "$ROOT/src/runtime/os/components/20-gpt-partition-device.c" \
  "$ROOT/pengujian/os/uji_gpt_partition_device_fase642.c" \
  -o "$BUILD/uji-gpt-partition-device"
"$BUILD/uji-gpt-partition-device"
echo "[LULUS] Phase 642 GPT PARTUUID to bounded partition slice."
