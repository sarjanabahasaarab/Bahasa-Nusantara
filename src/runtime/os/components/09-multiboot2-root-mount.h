#ifndef NUSANTARA_COMPONENT_09_MULTIBOOT2_ROOT_MOUNT_H
#define NUSANTARA_COMPONENT_09_MULTIBOOT2_ROOT_MOUNT_H
#include "09-multiboot2-root-device.h"
#include "20-fs-mount-v3-partuuid.h"

typedef struct {
    const nus_block_device *parent_device;
    nus_gpt_device_workspace *gpt_workspace;
    void *parent_flush_context;
    nus_partition_flush_fn parent_flush;
    nus_partition_block_device_context *partition_context;
    nus_block_device *partition_device;
    nus_gpt_partition_info *partition;
    uint8_t *journal_payload_scratch; size_t journal_payload_capacity;
    uint8_t *journal_header_scratch; size_t journal_header_capacity;
    uint8_t *bitmap_buffer; size_t bitmap_capacity;
    uint8_t *io_scratch; size_t io_scratch_capacity;
    uint8_t *inode_scratch; size_t inode_scratch_capacity;
    uint8_t *directory_scratch; size_t directory_scratch_capacity;
    uint8_t *extent_map_scratch; size_t extent_map_scratch_capacity;
    nus_fs_data_extent *extent_scratch; size_t extent_capacity;
    uint8_t *extent_claim_bitmap; size_t extent_claim_bitmap_capacity;
    nus_fs_v3_mount *mount;
    nus_fs_inode_v2_table *inode_table;
    nus_fs_inode_v2_slot *candidate_inode_slots; size_t candidate_inode_capacity;
    nus_fs_directory_table *directories;
    nus_fs_directory_entry *candidate_directory_entries; size_t candidate_directory_capacity;
    uint64_t *replayed_sequence;
    nus_gpt_status *partition_status;
    nus_fs_v3_mount_result *filesystem_status;
} nus_mb2_root_mount_workspace;

typedef enum {
    NUS_MB2_ROOT_MOUNT_OK = 0,
    NUS_MB2_ROOT_MOUNT_INVALID = 1,
    NUS_MB2_ROOT_MOUNT_NO_ROOT = 2,
    NUS_MB2_ROOT_MOUNT_UNSUPPORTED_ROOT = 3,
    NUS_MB2_ROOT_MOUNT_PARTITION = 4,
    NUS_MB2_ROOT_MOUNT_FILESYSTEM = 5
} nus_mb2_root_mount_result;

/* Parse root=PARTUUID from a bounded Multiboot2 info block and mount NUSFS v3.
 * The caller must supply a ready, serialized parent block device and all
 * long-lived disjoint workspaces. No allocation or hardware discovery occurs.
 * Existing mounts/outputs are only published by the underlying transactional
 * PARTUUID mount after complete filesystem validation. */
nus_mb2_root_mount_result nus_mb2_mount_root_filesystem(
    const void *multiboot_info, size_t multiboot_info_bytes,
    const nus_mb2_root_mount_workspace *workspace);
#endif
