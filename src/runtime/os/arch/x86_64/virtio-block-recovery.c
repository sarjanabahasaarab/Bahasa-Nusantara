#include "virtio-block-recovery.h"

int nus_virtio_blk_recovery_init(
    nus_virtio_blk_recovery_guard *guard, uint16_t outstanding_requests) {
    if (guard == 0) return -1;
    guard->outstanding_requests = outstanding_requests;
    guard->timeout_seen = 0u;
    guard->dma_quiesced = 0u;
    return 0;
}

int nus_virtio_blk_recovery_mark_timeout(
    nus_virtio_blk_recovery_guard *guard) {
    if (guard == 0 || guard->dma_quiesced > 1u ||
        guard->timeout_seen > 1u) return -1;
    guard->timeout_seen = 1u;
    return 0;
}

int nus_virtio_blk_recovery_retire_completed(
    nus_virtio_blk_recovery_guard *guard) {
    if (guard == 0 || guard->outstanding_requests == 0u ||
        guard->dma_quiesced != 0u) return -1;
    --guard->outstanding_requests;
    return 0;
}

int nus_virtio_blk_recovery_confirm_quiesced(
    nus_virtio_blk_recovery_guard *guard,
    uint8_t device_stopped,
    uint8_t bus_master_disabled,
    uint8_t reset_completed,
    uint8_t interrupts_synchronized) {
    if (guard == 0 || guard->timeout_seen != 1u ||
        device_stopped != 1u || bus_master_disabled != 1u ||
        reset_completed != 1u || interrupts_synchronized != 1u)
        return -1;
    guard->dma_quiesced = 1u;
    return 0;
}

int nus_virtio_blk_recovery_may_release_dma(
    const nus_virtio_blk_recovery_guard *guard) {
    if (guard == 0 || guard->timeout_seen > 1u ||
        guard->dma_quiesced > 1u) return -1;
    if (guard->outstanding_requests == 0u || guard->dma_quiesced == 1u)
        return 1;
    return 0;
}
