#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/pengujian/os/uji_virtio_block_pci_resources_fase687.c" \
  "$ROOT/src/runtime/os/arch/x86_64/pci-config.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-pci-resources.c" \
  -o "$BUILD/uji-virtio-pci-resources"
"$BUILD/uji-virtio-pci-resources"
