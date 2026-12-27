#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/pci-config.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-pci-decode.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-pci-bringup.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-startup.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-reset.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-features.c" \
  "$ROOT/pengujian/os/uji_virtio_block_pci_bringup_fase681.c" \
  -o "$BUILD/uji-virtio-block-pci-bringup"
"$BUILD/uji-virtio-block-pci-bringup"
