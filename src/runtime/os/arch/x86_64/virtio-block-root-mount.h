#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_ROOT_MOUNT_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_ROOT_MOUNT_H

#include <stddef.h>
#include "virtio-block-device.h"
#include "../../components/09-multiboot2-root-mount.h"

typedef enum {
    NUS_VIRTIO_ROOT_MOUNT_OK = 0,
    NUS_VIRTIO_ROOT_MOUNT_INVALID = -1,
    NUS_VIRTIO_ROOT_MOUNT_DEVICE_NOT_READY = -2,
    NUS_VIRTIO_ROOT_MOUNT_DEVICE_MISMATCH = -3,
    NUS_VIRTIO_ROOT_MOUNT_FLUSH_UNAVAILABLE = -4,
    NUS_VIRTIO_ROOT_MOUNT_FAILED = -5
} nus_virtio_root_mount_result;

/*
 * Bridge an already activated VirtIO Block adapter to the Multiboot2
 * PARTUUID -> GPT -> NUSFS v3 root mount path.
 *
 * This function deliberately does not discover PCI, allocate DMA, reset the
 * controller, or activate Bus Master/DRIVER_OK. The caller must complete those
 * lifecycle steps first and serialize all block I/O. It validates the live
 * DRIVER_OK + FEATURES_OK + FLUSH contract, binds the exact adapter as both
 * block-device context and journal-flush context, then delegates to the
 * transactional root-mount implementation.
 *
 * The workspace is copied locally so the caller's reusable scratch descriptor
 * is not mutated. All pointed-to storage remains caller-owned and must remain
 * valid for the duration of the mount.
 */
nus_virtio_root_mount_result nus_virtio_blk_mount_multiboot2_root(
    nus_virtio_blk_block_device *adapter,
    nus_block_device *block_device,
    const void *multiboot_info,
    size_t multiboot_info_bytes,
    const nus_mb2_root_mount_workspace *workspace);

#endif
