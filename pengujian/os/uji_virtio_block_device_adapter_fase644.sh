#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/arch/x86_64" \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_virtio_block_device_adapter_fase644.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-device.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-wait.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-queue.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-descriptor-chain.c" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-sync.c" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-buffer.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-notify.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-features.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  -o "$BUILD/uji-virtio-block-device-adapter"
"$BUILD/uji-virtio-block-device-adapter"
echo "[LULUS] VirtIO Block to generic block-device adapter."
