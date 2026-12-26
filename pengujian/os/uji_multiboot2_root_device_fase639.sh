#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
 -I "$ROOT/src/runtime/os/components" \
 "$ROOT/pengujian/os/uji_multiboot2_root_device_fase639.c" \
 "$ROOT/src/runtime/os/components/09-multiboot2-root-device.c" \
 -o "$BUILD/uji-root-device"
"$BUILD/uji-root-device"
echo "[LULUS] Multiboot2 root PARTUUID: validasi MBI, tag, UUID, duplikasi dan atomic output."
