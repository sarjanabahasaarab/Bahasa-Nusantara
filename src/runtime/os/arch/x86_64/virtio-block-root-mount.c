#include "virtio-block-root-mount.h"
#include "virtio-pci-features.h"
#include "virtio-block.h"

nus_virtio_root_mount_result nus_virtio_blk_mount_multiboot2_root(
    nus_virtio_blk_block_device *adapter,
    nus_block_device *block_device,
    const void *multiboot_info,
    size_t multiboot_info_bytes,
    const nus_mb2_root_mount_workspace *workspace) {
    nus_mb2_root_mount_workspace bound;
    int flush_feature;

    if (adapter == 0 || block_device == 0 || multiboot_info == 0 ||
        multiboot_info_bytes < 16u || workspace == 0)
        return NUS_VIRTIO_ROOT_MOUNT_INVALID;

    if (adapter->state != NUS_VIRTIO_BLK_DEVICE_READY)
        return NUS_VIRTIO_ROOT_MOUNT_DEVICE_NOT_READY;

    if (block_device->context != adapter ||
        block_device->total_blocks != adapter->capacity_sectors ||
        block_device->block_size != NUS_VIRTIO_BLK_SECTOR_SIZE ||
        block_device->read_blocks == 0 || block_device->write_blocks == 0)
        return NUS_VIRTIO_ROOT_MOUNT_DEVICE_MISMATCH;

    flush_feature = nus_virtio_pci_has_negotiated_feature(
        &adapter->common, NUS_VIRTIO_BLK_F_FLUSH);
    if (flush_feature < 0) return NUS_VIRTIO_ROOT_MOUNT_FAILED;
    if (flush_feature != 1) return NUS_VIRTIO_ROOT_MOUNT_FLUSH_UNAVAILABLE;

    bound = *workspace;
    bound.parent_device = block_device;
    bound.parent_flush_context = adapter;
    bound.parent_flush = nus_virtio_blk_block_device_flush;

    return nus_mb2_mount_root_filesystem(
        multiboot_info, multiboot_info_bytes, &bound) ==
        NUS_MB2_ROOT_MOUNT_OK ?
        NUS_VIRTIO_ROOT_MOUNT_OK : NUS_VIRTIO_ROOT_MOUNT_FAILED;
}
