#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/arch/x86_64" \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/src/runtime/os/arch/x86_64/pci-config.c" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-buffer.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-queue.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-descriptor-chain.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-dma-resources.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-activate.c" \
  "$ROOT/pengujian/os/uji_virtio_block_activate_fase683.c" \
  -o "$BUILD/uji-virtio-block-activate"
"$BUILD/uji-virtio-block-activate"
