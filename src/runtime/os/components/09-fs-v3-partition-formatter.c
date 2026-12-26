#include "09-fs-v3-partition-formatter.h"

nus_fs_v3_format_result nus_fs_format_v3_partition_durable(
    const nus_block_device *parent,
    void *flush_context, nus_partition_flush_fn parent_flush,
    const nus_fs_v3_format_target *target,
    const nus_fs_v3_format_authorization *authorization,
    const nus_fs_v3_format_layout *layout,
    const nus_fs_v3_format_workspace *workspace) {
    nus_partition_block_device_context slice_context;
    nus_block_device slice;
    nus_fs_journal_durable_device durable;
    nus_block_io_result initialized;
    if (!parent || !parent->write_blocks || !parent_flush || !target || !authorization ||
        !layout || !workspace)
        return NUS_FS_V3_FORMAT_INVALID;
    initialized = nus_partition_block_device_init(
        &slice_context, parent, target->partition_start_lba,
        target->partition_blocks, flush_context, parent_flush, &slice);
    if (initialized != NUS_BLOCK_IO_OK)
        return NUS_FS_V3_FORMAT_TARGET_MISMATCH;
    durable.device = &slice;
    durable.flush_context = &slice_context;
    durable.flush = nus_partition_block_device_flush;
    return nus_fs_format_v3_durable(&durable, target, authorization,
        layout, workspace);
}
