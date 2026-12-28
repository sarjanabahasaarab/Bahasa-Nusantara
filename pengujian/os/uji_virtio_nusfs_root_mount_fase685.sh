#!/usr/bin/env bash
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
BUILD="$(mktemp -d)"
trap 'rm -rf "$BUILD"' EXIT
CC="${CC:-cc}"
"$CC" -std=c11 -Wall -Wextra -Werror -pedantic -O2 \
  -I "$ROOT/src/runtime/os/arch/x86_64" \
  -I "$ROOT/src/runtime/os/components" \
  "$ROOT/pengujian/os/uji_virtio_nusfs_root_mount_fase685.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-device.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-root-mount.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-block-wait.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-queue.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-descriptor-chain.c" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-sync.c" \
  "$ROOT/src/runtime/os/arch/x86_64/dma-buffer.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-notify.c" \
  "$ROOT/src/runtime/os/arch/x86_64/virtio-pci-features.c" \
  "$ROOT/src/runtime/os/components/09-multiboot2-root-device.c" \
  "$ROOT/src/runtime/os/components/09-multiboot2-root-mount.c" \
  "$ROOT/src/runtime/os/components/20-fs-mount-v3-partuuid.c" \
  "$ROOT/src/runtime/os/components/20-gpt-partition-device.c" \
  "$ROOT/src/runtime/os/components/09-fs-mount-v3.c" \
  "$ROOT/src/runtime/os/components/09-fs-superblock-v3.c" \
  "$ROOT/src/runtime/os/components/09-fs-format-v3-plan.c" \
  "$ROOT/src/runtime/os/components/09-filesystem-journal-batch.c" \
  "$ROOT/src/runtime/os/components/09-bitmap-persistence.c" \
  "$ROOT/src/runtime/os/components/09-block-bitmap.c" \
  "$ROOT/src/runtime/os/components/09-block-device-io.c" \
  "$ROOT/src/runtime/os/components/09-partition-block-device.c" \
  "$ROOT/src/runtime/os/components/19-gpt-reader.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2-table-io.c" \
  "$ROOT/src/runtime/os/components/09-inode-v2.c" \
  "$ROOT/src/runtime/os/components/09-extent-map-format.c" \
  "$ROOT/src/runtime/os/components/09-extent-map-io.c" \
  "$ROOT/src/runtime/os/components/09-inode-extent-map-io.c" \
  "$ROOT/src/runtime/os/components/09-file-metadata.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2-io.c" \
  "$ROOT/src/runtime/os/components/09-directory-record-v2.c" \
  "$ROOT/src/runtime/os/components/09-directory-table.c" \
  -o "$BUILD/uji-virtio-nusfs-root-mount"
"$BUILD/uji-virtio-nusfs-root-mount"
echo "[LULUS] Phase 685 VirtIO-backed NUSFS root mount."
