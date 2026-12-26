#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-pci-bind.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-capability-map.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-mapped-config.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-config.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-capacity.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-mmio-map.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci.c" \
  "$ROOT/src/runtime/os/arch/x86_64/pci-config.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-mapped-common.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-notify-region.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-notify.c" \
  "$ROOT/pengujian/os/uji_virtio_block_pci_bind_fase647.c" \
  -o "$BUILD/uji-virtio-block-pci-bind"
"$BUILD/uji-virtio-block-pci-bind"
