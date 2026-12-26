#include "20-gpt-partition-device.h"

#include <stdint.h>

typedef struct {
    const void *pointer;
    size_t bytes;
} nus_gpt_output_range;

static int output_ranges_overlap(const void *a, size_t a_bytes,
                                const void *b, size_t b_bytes) {
    uintptr_t aa = (uintptr_t)a;
    uintptr_t bb = (uintptr_t)b;

    if (a == NULL || b == NULL || a_bytes == 0u || b_bytes == 0u)
        return 1;
    if (a_bytes > UINTPTR_MAX - aa || b_bytes > UINTPTR_MAX - bb)
        return 1;
    return aa < bb + b_bytes && bb < aa + a_bytes;
}

static void workspace_ranges(const nus_gpt_device_workspace *workspace,
                             nus_gpt_output_range scratch[5]) {
    scratch[0] = (nus_gpt_output_range){
        workspace->sector_scratch, workspace->sector_scratch_capacity};
    scratch[1] = (nus_gpt_output_range){
        workspace->primary_header_scratch, workspace->primary_header_capacity};
    scratch[2] = (nus_gpt_output_range){
        workspace->backup_header_scratch, workspace->backup_header_capacity};
    scratch[3] = (nus_gpt_output_range){
        workspace->primary_entries_scratch, workspace->primary_entries_capacity};
    scratch[4] = (nus_gpt_output_range){
        workspace->backup_entries_scratch, workspace->backup_entries_capacity};
}

static int workspace_is_disjoint(
    const nus_block_device *parent, const char *partuuid,
    size_t partuuid_length, const nus_gpt_device_workspace *workspace) {
    nus_gpt_output_range scratch[5];

    if (output_ranges_overlap(workspace, sizeof(*workspace),
                              parent, sizeof(*parent)) ||
        output_ranges_overlap(workspace, sizeof(*workspace),
                              partuuid, partuuid_length))
        return 0;
    workspace_ranges(workspace, scratch);
    for (size_t i = 0u; i < 5u; ++i) {
        if (scratch[i].pointer == NULL || scratch[i].bytes == 0u ||
            output_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                  parent, sizeof(*parent)) ||
            output_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                  workspace, sizeof(*workspace)) ||
            output_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                  partuuid, partuuid_length))
            return 0;
        for (size_t j = 0u; j < i; ++j) {
            if (output_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                      scratch[j].pointer, scratch[j].bytes))
                return 0;
        }
    }
    return 1;
}

static int outputs_are_disjoint(
    const nus_block_device *parent,
    const char *partuuid,
    size_t partuuid_length,
    const nus_gpt_device_workspace *workspace,
    const nus_gpt_output_range outputs[3]) {
    nus_gpt_output_range scratch[5];
    workspace_ranges(workspace, scratch);

    for (size_t i = 0u; i < 3u; ++i) {
        if (outputs[i].pointer == NULL || outputs[i].bytes == 0u ||
            output_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                  parent, sizeof(*parent)) ||
            output_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                  workspace, sizeof(*workspace)) ||
            output_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                  partuuid, partuuid_length))
            return 0;
        for (size_t j = i + 1u; j < 3u; ++j) {
            if (output_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                      outputs[j].pointer, outputs[j].bytes))
                return 0;
        }
        for (size_t j = 0u; j < 5u; ++j) {
            if (output_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                      scratch[j].pointer, scratch[j].bytes))
                return 0;
        }
    }
    return 1;
}

nus_gpt_status nus_gpt_open_partition_by_partuuid(
    const nus_block_device *parent,
    const char *partuuid,
    size_t partuuid_length,
    nus_gpt_device_workspace *workspace,
    void *flush_context,
    nus_partition_flush_fn flush,
    nus_partition_block_device_context *context_out,
    nus_block_device *slice_out,
    nus_gpt_partition_info *partition_out) {
    nus_gpt_partition_info candidate_partition;
    nus_partition_block_device_context candidate_context;
    nus_block_device candidate_slice;
    nus_gpt_output_range outputs[3];
    nus_gpt_status discovered;
    nus_block_io_result initialized;

    if (parent == NULL || partuuid == NULL || partuuid_length != 36u ||
        workspace == NULL || flush == NULL || context_out == NULL ||
        slice_out == NULL || partition_out == NULL)
        return NUS_GPT_INVALID_ARGUMENT;

    outputs[0] = (nus_gpt_output_range){context_out, sizeof(*context_out)};
    outputs[1] = (nus_gpt_output_range){slice_out, sizeof(*slice_out)};
    outputs[2] = (nus_gpt_output_range){partition_out, sizeof(*partition_out)};
    if (!workspace_is_disjoint(parent, partuuid, partuuid_length, workspace) ||
        !outputs_are_disjoint(parent, partuuid, partuuid_length,
                              workspace, outputs))
        return NUS_GPT_INVALID_ARGUMENT;

    discovered = nus_gpt_device_find_partition_by_partuuid(
        parent, partuuid, partuuid_length, workspace, &candidate_partition);
    if (discovered != NUS_GPT_OK)
        return discovered;

    initialized = nus_partition_block_device_init(
        &candidate_context, parent,
        candidate_partition.first_lba, candidate_partition.block_count,
        flush_context, flush, &candidate_slice);
    if (initialized != NUS_BLOCK_IO_OK)
        return NUS_GPT_INVALID_ARGUMENT;

    *context_out = candidate_context;
    candidate_slice.context = context_out;
    *slice_out = candidate_slice;
    *partition_out = candidate_partition;
    return NUS_GPT_OK;
}
