#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/arch/x86_64/pci-config.c" \
  "$ROOT/src/runtime/os/arch/x86_64/pci-mmio-range.c" \
  "$ROOT/src/runtime/os/arch/x86_64/pci-mmio-map.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-pci-mmio-owner.c" \
  "$ROOT/pengujian/os/uji_virtio_block_pci_mmio_owner_fase651.c" \
  -o "$BUILD/uji-virtio-block-pci-mmio-owner"
"$BUILD/uji-virtio-block-pci-mmio-owner"
