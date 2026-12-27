#include "20-fs-mount-v3-partuuid.h"

#include <stdint.h>

typedef struct {
    const void *pointer;
    size_t bytes;
} nus_partuuid_range;

static int partuuid_ranges_overlap(const void *a, size_t a_bytes,
                                   const void *b, size_t b_bytes) {
    uintptr_t aa = (uintptr_t)a;
    uintptr_t bb = (uintptr_t)b;

    if (a == NULL || b == NULL || a_bytes == 0u || b_bytes == 0u)
        return 1;
    if (a_bytes > UINTPTR_MAX - aa || b_bytes > UINTPTR_MAX - bb)
        return 1;
    return aa < bb + b_bytes && bb < aa + a_bytes;
}

static int partuuid_outputs_disjoint(
    const nus_block_device *parent, const char *partuuid,
    size_t partuuid_length, const nus_gpt_device_workspace *workspace,
    const nus_partuuid_range outputs[3],
    const nus_partuuid_range protected_ranges[19]) {
    const nus_partuuid_range scratch[5] = {
        {workspace->sector_scratch, workspace->sector_scratch_capacity},
        {workspace->primary_header_scratch, workspace->primary_header_capacity},
        {workspace->backup_header_scratch, workspace->backup_header_capacity},
        {workspace->primary_entries_scratch, workspace->primary_entries_capacity},
        {workspace->backup_entries_scratch, workspace->backup_entries_capacity}
    };

    if (partuuid_ranges_overlap(workspace, sizeof(*workspace),
                                parent, sizeof(*parent)) ||
        partuuid_ranges_overlap(workspace, sizeof(*workspace),
                                partuuid, partuuid_length))
        return 0;

    for (size_t i = 0u; i < 19u; ++i) {
        if (protected_ranges[i].pointer == NULL ||
            protected_ranges[i].bytes == 0u ||
            partuuid_ranges_overlap(protected_ranges[i].pointer,
                                    protected_ranges[i].bytes,
                                    parent, sizeof(*parent)) ||
            partuuid_ranges_overlap(protected_ranges[i].pointer,
                                    protected_ranges[i].bytes,
                                    workspace, sizeof(*workspace)) ||
            partuuid_ranges_overlap(protected_ranges[i].pointer,
                                    protected_ranges[i].bytes,
                                    partuuid, partuuid_length))
            return 0;
    }

    for (size_t i = 0u; i < 5u; ++i) {
        if (scratch[i].pointer == NULL || scratch[i].bytes == 0u ||
            partuuid_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                    parent, sizeof(*parent)) ||
            partuuid_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                    workspace, sizeof(*workspace)) ||
            partuuid_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                    partuuid, partuuid_length))
            return 0;
        for (size_t j = 0u; j < i; ++j) {
            if (partuuid_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                        scratch[j].pointer, scratch[j].bytes))
                return 0;
        }
        for (size_t j = 0u; j < 19u; ++j) {
            if (partuuid_ranges_overlap(scratch[i].pointer, scratch[i].bytes,
                                        protected_ranges[j].pointer,
                                        protected_ranges[j].bytes))
                return 0;
        }
    }

    for (size_t i = 0u; i < 3u; ++i) {
        if (outputs[i].pointer == NULL || outputs[i].bytes == 0u ||
            partuuid_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                    parent, sizeof(*parent)) ||
            partuuid_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                    workspace, sizeof(*workspace)) ||
            partuuid_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                    partuuid, partuuid_length))
            return 0;
        for (size_t j = i + 1u; j < 3u; ++j) {
            if (partuuid_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                        outputs[j].pointer, outputs[j].bytes))
                return 0;
        }
        for (size_t j = 0u; j < 5u; ++j) {
            if (partuuid_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                        scratch[j].pointer, scratch[j].bytes))
                return 0;
        }
        for (size_t j = 0u; j < 19u; ++j) {
            if (partuuid_ranges_overlap(outputs[i].pointer, outputs[i].bytes,
                                        protected_ranges[j].pointer,
                                        protected_ranges[j].bytes))
                return 0;
        }
    }
    return 1;
}

nus_fs_v3_partuuid_mount_result nus_fs_mount_v3_from_partuuid(
    const nus_block_device *parent,
    const char *partuuid,
    size_t partuuid_length,
    nus_gpt_device_workspace *gpt_workspace,
    void *parent_flush_context,
    nus_partition_flush_fn parent_flush,
    nus_partition_block_device_context *partition_context_out,
    nus_block_device *partition_device_out,
    nus_gpt_partition_info *partition_out,
    uint8_t *journal_payload_scratch, size_t journal_payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *io_scratch, size_t io_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    uint8_t *extent_map_scratch, size_t extent_map_scratch_capacity,
    nus_fs_data_extent *extent_scratch, size_t extent_capacity,
    uint8_t *extent_claim_bitmap, size_t extent_claim_bitmap_capacity,
    nus_fs_v3_mount *mount_output,
    nus_fs_inode_v2_table *inode_table,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    uint64_t *replayed_sequence,
    nus_gpt_status *partition_status,
    nus_fs_v3_mount_result *filesystem_status) {
    nus_partition_block_device_context candidate_context;
    nus_block_device candidate_device;
    nus_gpt_partition_info candidate_partition;
    nus_fs_journal_durable_device durable;
    nus_gpt_status discovered;
    nus_fs_v3_mount_result mounted;
    nus_partuuid_range outputs[3];
    nus_partuuid_range protected_ranges[19];

    if (parent == NULL || partuuid == NULL || partuuid_length != 36u ||
        gpt_workspace == NULL || parent_flush == NULL ||
        partition_context_out == NULL || partition_device_out == NULL ||
        partition_out == NULL || mount_output == NULL ||
        partition_status == NULL || filesystem_status == NULL)
        return NUS_FS_V3_PARTUUID_MOUNT_INVALID;

    outputs[0] = (nus_partuuid_range){
        partition_context_out, sizeof(*partition_context_out)};
    outputs[1] = (nus_partuuid_range){
        partition_device_out, sizeof(*partition_device_out)};
    outputs[2] = (nus_partuuid_range){
        partition_out, sizeof(*partition_out)};

    if (extent_capacity > SIZE_MAX / sizeof(*extent_scratch) ||
        candidate_inode_capacity > SIZE_MAX / sizeof(*candidate_inode_slots) ||
        candidate_directory_capacity > SIZE_MAX / sizeof(*candidate_directory_entries))
        return NUS_FS_V3_PARTUUID_MOUNT_INVALID;

    protected_ranges[0] = (nus_partuuid_range){journal_payload_scratch, journal_payload_capacity};
    protected_ranges[1] = (nus_partuuid_range){journal_header_scratch, journal_header_capacity};
    protected_ranges[2] = (nus_partuuid_range){bitmap_buffer, bitmap_capacity};
    protected_ranges[3] = (nus_partuuid_range){io_scratch, io_scratch_capacity};
    protected_ranges[4] = (nus_partuuid_range){inode_scratch, inode_scratch_capacity};
    protected_ranges[5] = (nus_partuuid_range){directory_scratch, directory_scratch_capacity};
    protected_ranges[6] = (nus_partuuid_range){extent_map_scratch, extent_map_scratch_capacity};
    protected_ranges[7] = (nus_partuuid_range){extent_scratch, extent_capacity * sizeof(*extent_scratch)};
    protected_ranges[8] = (nus_partuuid_range){extent_claim_bitmap, extent_claim_bitmap_capacity};
    protected_ranges[9] = (nus_partuuid_range){mount_output, sizeof(*mount_output)};
    protected_ranges[10] = (nus_partuuid_range){inode_table, sizeof(*inode_table)};
    protected_ranges[11] = (nus_partuuid_range){
        inode_table != NULL ? inode_table->slots : NULL,
        inode_table != NULL && inode_table->slots != NULL &&
        inode_table->capacity <= SIZE_MAX / sizeof(*inode_table->slots) ?
            inode_table->capacity * sizeof(*inode_table->slots) : 0u};
    protected_ranges[12] = (nus_partuuid_range){
        candidate_inode_slots, candidate_inode_capacity * sizeof(*candidate_inode_slots)};
    protected_ranges[13] = (nus_partuuid_range){directories, sizeof(*directories)};
    protected_ranges[14] = (nus_partuuid_range){
        directories != NULL ? directories->entries : NULL,
        directories != NULL && directories->entries != NULL &&
        directories->capacity <= SIZE_MAX / sizeof(*directories->entries) ?
            directories->capacity * sizeof(*directories->entries) : 0u};
    protected_ranges[15] = (nus_partuuid_range){
        candidate_directory_entries,
        candidate_directory_capacity * sizeof(*candidate_directory_entries)};
    protected_ranges[16] = (nus_partuuid_range){replayed_sequence, sizeof(*replayed_sequence)};
    protected_ranges[17] = (nus_partuuid_range){partition_status, sizeof(*partition_status)};
    protected_ranges[18] = (nus_partuuid_range){filesystem_status, sizeof(*filesystem_status)};

    if (!partuuid_outputs_disjoint(parent, partuuid, partuuid_length,
                                   gpt_workspace, outputs, protected_ranges))
        return NUS_FS_V3_PARTUUID_MOUNT_INVALID;

    discovered = nus_gpt_open_partition_by_partuuid(
        parent, partuuid, partuuid_length, gpt_workspace,
        parent_flush_context, parent_flush,
        &candidate_context, &candidate_device, &candidate_partition);
    *partition_status = discovered;
    if (discovered != NUS_GPT_OK)
        return NUS_FS_V3_PARTUUID_MOUNT_PARTITION_DISCOVERY;

    durable = (nus_fs_journal_durable_device){
        &candidate_device, &candidate_context,
        nus_partition_block_device_flush
    };
    mounted = nus_fs_mount_v3_durable(
        &durable,
        journal_payload_scratch, journal_payload_capacity,
        journal_header_scratch, journal_header_capacity,
        bitmap_buffer, bitmap_capacity,
        io_scratch, io_scratch_capacity,
        inode_scratch, inode_scratch_capacity,
        directory_scratch, directory_scratch_capacity,
        extent_map_scratch, extent_map_scratch_capacity,
        extent_scratch, extent_capacity,
        extent_claim_bitmap, extent_claim_bitmap_capacity,
        mount_output, inode_table,
        candidate_inode_slots, candidate_inode_capacity,
        directories, candidate_directory_entries, candidate_directory_capacity,
        replayed_sequence);
    *filesystem_status = mounted;
    if (mounted != NUS_FS_V3_MOUNT_OK)
        return NUS_FS_V3_PARTUUID_MOUNT_FILESYSTEM;

    *partition_context_out = candidate_context;
    candidate_device.context = partition_context_out;
    *partition_device_out = candidate_device;
    *partition_out = candidate_partition;
    return NUS_FS_V3_PARTUUID_MOUNT_OK;
}
