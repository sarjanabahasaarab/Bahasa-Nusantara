#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-pci-discovery.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci.c" \
  "$ROOT/src/runtime/os/arch/x86_64/pci-config.c" \
  "$ROOT/pengujian/os/uji_virtio_block_pci_discovery_fase646.c" \
  -o "$BUILD/uji-virtio-block-pci-discovery"
"$BUILD/uji-virtio-block-pci-discovery"
