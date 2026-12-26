#ifndef NUSANTARA_COMPONENT_09_FS_V3_PARTITION_FORMATTER_H
#define NUSANTARA_COMPONENT_09_FS_V3_PARTITION_FORMATTER_H
#include "09-fs-v3-formatter.h"
#include "09-partition-block-device.h"

/*
 * Safely formats a GPT-selected partition through a bounded slice of the
 * parent disk. target/auth identity and geometry must originate from the
 * installer's validated GPT/device-selection snapshot.
 */
nus_fs_v3_format_result nus_fs_format_v3_partition_durable(
    const nus_block_device *parent,
    void *flush_context, nus_partition_flush_fn parent_flush,
    const nus_fs_v3_format_target *target,
    const nus_fs_v3_format_authorization *authorization,
    const nus_fs_v3_format_layout *layout,
    const nus_fs_v3_format_workspace *workspace);
#endif
