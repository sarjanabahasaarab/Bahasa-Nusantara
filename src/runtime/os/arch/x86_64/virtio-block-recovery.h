#ifndef NUSANTARA_X86_64_VIRTIO_BLOCK_RECOVERY_H
#define NUSANTARA_X86_64_VIRTIO_BLOCK_RECOVERY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nus_virtio_blk_recovery_guard {
    uint16_t outstanding_requests;
    uint8_t timeout_seen;
    uint8_t dma_quiesced;
} nus_virtio_blk_recovery_guard;

/*
 * Initialize with the number of requests whose device DMA may still be live.
 * A request may be retired only after its completion has been validated and
 * reclaimed by the normal completion dispatcher.
 */
int nus_virtio_blk_recovery_init(
    nus_virtio_blk_recovery_guard *guard, uint16_t outstanding_requests);

/* Record a timeout. This never cancels I/O or authorizes freeing DMA memory. */
int nus_virtio_blk_recovery_mark_timeout(
    nus_virtio_blk_recovery_guard *guard);

/* Retire exactly one request after successful normal completion/reclaim. */
int nus_virtio_blk_recovery_retire_completed(
    nus_virtio_blk_recovery_guard *guard);

/*
 * Confirm that no device DMA can continue after a recovery operation.
 * All evidence values must be exactly 1: device stopped, PCI bus mastering
 * disabled, reset completed/read back, and interrupt delivery synchronized.
 * These are caller assertions, not hardware actions performed here.
 */
int nus_virtio_blk_recovery_confirm_quiesced(
    nus_virtio_blk_recovery_guard *guard,
    uint8_t device_stopped,
    uint8_t bus_master_disabled,
    uint8_t reset_completed,
    uint8_t interrupts_synchronized);

/*
 * Returns 1 when request DMA buffers may be released, 0 while they must be
 * retained, or a negative value for invalid state. This does not reset the
 * software descriptor pool or reclaim descriptors after device reset.
 */
int nus_virtio_blk_recovery_may_release_dma(
    const nus_virtio_blk_recovery_guard *guard);

#ifdef __cplusplus
}
#endif
#endif
