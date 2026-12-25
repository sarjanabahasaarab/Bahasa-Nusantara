#ifndef NUSANTARA_COMPONENT_09_FS_V3_FORMATTER_H
#define NUSANTARA_COMPONENT_09_FS_V3_FORMATTER_H
#include "09-fs-v3-metadata-transaction.h"
#include "09-fs-superblock-v3.h"
#include "09-inode-v2.h"

#define NUS_FS_V3_FORMAT_CONFIRMATION "FORMAT NUSANTARA PARTITION"
#define NUS_FS_V3_FORMAT_DEVICE_ID_BYTES 16u

typedef struct {
    uint64_t partition_start_lba;
    uint64_t partition_blocks;
    uint32_t block_size;
    uint8_t device_identity[NUS_FS_V3_FORMAT_DEVICE_ID_BYTES];
} nus_fs_v3_format_target;

typedef struct {
    uint64_t confirmed_partition_start_lba;
    uint64_t confirmed_partition_blocks;
    uint32_t confirmed_block_size;
    uint8_t confirmed_device_identity[NUS_FS_V3_FORMAT_DEVICE_ID_BYTES];
    char confirmation[32];
} nus_fs_v3_format_authorization;

typedef struct {
    uint8_t *bitmap_image;
    size_t bitmap_image_capacity;
    uint8_t *inode_table_image;
    size_t inode_table_image_capacity;
    uint8_t *directory_image;
    size_t directory_image_capacity;
    uint8_t *metadata_payload_scratch;
    size_t metadata_payload_capacity;
    uint8_t *journal_header_scratch;
    size_t journal_header_capacity;
    uint8_t *superblock_block_scratch;
    size_t superblock_block_capacity;
} nus_fs_v3_format_workspace;

typedef enum {
    NUS_FS_V3_FORMAT_OK = 0,
    NUS_FS_V3_FORMAT_INVALID = 1,
    NUS_FS_V3_FORMAT_NOT_AUTHORIZED = 2,
    NUS_FS_V3_FORMAT_TARGET_MISMATCH = 3,
    NUS_FS_V3_FORMAT_LAYOUT = 4,
    NUS_FS_V3_FORMAT_CAPACITY = 5,
    NUS_FS_V3_FORMAT_ALIAS = 6,
    NUS_FS_V3_FORMAT_JOURNAL_INIT = 7,
    NUS_FS_V3_FORMAT_METADATA = 8,
    NUS_FS_V3_FORMAT_SUPERBLOCK = 9,
    NUS_FS_V3_FORMAT_DEVICE = 10
} nus_fs_v3_format_result;

/*
 * Destructively initializes one partition-relative block device.
 * The target identity and exact partition geometry must be supplied by the
 * trusted device-enumeration/installer layer and repeated in authorization.
 * The confirmation phrase is an explicit UI/application guard, not a
 * cryptographic privilege boundary.
 *
 * Writes: zero journal header + flush; redo-journal transaction containing
 * bitmap/root inode/empty directory + flush barriers; superblock at LBA 0
 * last + flush. No write occurs before all arguments, geometry, capacities,
 * aliases, authorization and journal capacity have passed validation.
 *
 * A failed superblock publication leaves metadata initialized but unmounted;
 * rerunning the explicitly authorized format is safe. Device flush must mean
 * stable media, and the partition-slice device must enforce its own bounds.
 */
nus_fs_v3_format_result nus_fs_format_v3_durable(
    const nus_fs_journal_durable_device *durable,
    const nus_fs_v3_format_target *target,
    const nus_fs_v3_format_authorization *authorization,
    const nus_fs_v3_format_layout *layout,
    const nus_fs_v3_format_workspace *workspace);

#endif
