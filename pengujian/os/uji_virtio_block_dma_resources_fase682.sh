#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/arch/x86_64" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-buffer.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-queue.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-descriptor-chain.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-common.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-dma-resources.c" \
  "$ROOT/pengujian/os/uji_virtio_block_dma_resources_fase682.c" \
  -o "$BUILD/uji-virtio-block-dma-resources"
"$BUILD/uji-virtio-block-dma-resources"
