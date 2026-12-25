#ifndef NUSANTARA_COMPONENT_09_FILESYSTEM_JOURNAL_BATCH_H
#define NUSANTARA_COMPONENT_09_FILESYSTEM_JOURNAL_BATCH_H

#include "09-filesystem-journal.h"

#define NUS_FS_JOURNAL_BATCH_MAX_TARGETS 4u

typedef struct {
    uint64_t start_lba;
    uint64_t block_count;
} nus_fs_journal_range;

typedef struct {
    uint64_t target_lba;
    uint64_t block_count;
    uint64_t payload_offset_blocks;
} nus_fs_journal_target;

/* Multi-target redo transaction v2. Payload is the concatenation of target
 * images in descriptor order. Descriptors must cover it contiguously. The
 * caller reserves the journal and all target ranges exclusively. */
nus_fs_journal_result nus_fs_journal_batch_commit_durable(
    const nus_fs_journal_durable_device *durable,
    uint64_t journal_lba, uint64_t journal_blocks,
    const nus_fs_journal_target *targets, size_t target_count,
    const uint8_t *payload, size_t payload_capacity,
    uint64_t sequence, uint8_t *scratch, size_t scratch_capacity);

/* Replays all targets from one committed v2 record, then clears its header.
 * Recovery is idempotent and requires the same payload scratch capacity. */
nus_fs_journal_result nus_fs_journal_batch_recover_durable(
    const nus_fs_journal_durable_device *durable,
    uint64_t journal_lba, uint64_t journal_blocks,
    uint8_t *payload_scratch, size_t payload_capacity,
    uint8_t *header_scratch, size_t header_capacity,
    uint64_t *replayed_sequence);

/* Restricted recovery variant. Every journal target must be wholly contained
 * in one caller-approved range; ranges must be valid, non-overlapping, and
 * disjoint from the journal. Use this at mount boundaries before replaying
 * metadata from an untrusted on-disk journal header. */
nus_fs_journal_result nus_fs_journal_batch_recover_durable_scoped(
    const nus_fs_journal_durable_device *durable,
    uint64_t journal_lba, uint64_t journal_blocks,
    const nus_fs_journal_range *allowed_ranges, size_t allowed_range_count,
    uint8_t *payload_scratch, size_t payload_capacity,
    uint8_t *header_scratch, size_t header_capacity,
    uint64_t *replayed_sequence);

#endif
