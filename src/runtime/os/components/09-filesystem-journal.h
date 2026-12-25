#ifndef NUSANTARA_COMPONENT_09_FILESYSTEM_JOURNAL_H
#define NUSANTARA_COMPONENT_09_FILESYSTEM_JOURNAL_H

#include "09-block-device-io.h"

typedef enum {
    NUS_FS_JOURNAL_OK = 0,
    NUS_FS_JOURNAL_INVALID = 1,
    NUS_FS_JOURNAL_RANGE = 2,
    NUS_FS_JOURNAL_BUFFER_SMALL = 3,
    NUS_FS_JOURNAL_DEVICE = 4,
    NUS_FS_JOURNAL_CORRUPT = 5,
    NUS_FS_JOURNAL_SEQUENCE = 6
} nus_fs_journal_result;

/* Single-slot redo journal, version 1.
 * Layout: one header block followed by payload blocks. The caller reserves
 * the entire journal range and guarantees it does not overlap filesystem data.
 * Device callbacks must complete writes in order; the header block write must
 * be atomic at the device's failure boundary. Without those guarantees this
 * protocol cannot promise power-loss atomicity. */
nus_fs_journal_result nus_fs_journal_commit(
    const nus_block_device *device, uint64_t journal_lba,
    uint64_t journal_blocks, uint64_t target_lba,
    uint64_t payload_blocks, const uint8_t *payload,
    size_t payload_capacity, uint64_t sequence,
    uint8_t *scratch, size_t scratch_capacity);

/* Replays a committed transaction idempotently, then clears the journal.
 * An empty or uncommitted slot is cleared without touching the target. */
nus_fs_journal_result nus_fs_journal_recover(
    const nus_block_device *device, uint64_t journal_lba,
    uint64_t journal_blocks, uint8_t *scratch,
    size_t scratch_capacity, uint64_t *replayed_sequence);

#endif
