#ifndef NUSANTARA_COMPONENT_20_GPT_PARTITION_DEVICE_H
#define NUSANTARA_COMPONENT_20_GPT_PARTITION_DEVICE_H

#include "09-partition-block-device.h"
#include "19-gpt-reader.h"

/*
 * Resolve a PARTUUID from a validated GPT device and publish a bounded,
 * partition-relative block-device view.
 *
 * The caller owns context_out, slice_out, partition_out and every GPT
 * workspace buffer. context_out must remain alive and unchanged while the
 * returned slice is in use. The parent device and its callback context must
 * also outlive the slice.
 *
 * The operation is read-only with respect to the parent disk. It requires a
 * flush callback so the resulting slice can safely back durable filesystem
 * operations. All outputs are published only after GPT discovery and slice
 * initialization both succeed.
 *
 * The five GPT scratch buffers, workspace descriptor, parent descriptor,
 * PARTUUID byte range and three output objects must not overlap.
 */
nus_gpt_status nus_gpt_open_partition_by_partuuid(
    const nus_block_device *parent,
    const char *partuuid,
    size_t partuuid_length,
    nus_gpt_device_workspace *workspace,
    void *flush_context,
    nus_partition_flush_fn flush,
    nus_partition_block_device_context *context_out,
    nus_block_device *slice_out,
    nus_gpt_partition_info *partition_out);

#endif
