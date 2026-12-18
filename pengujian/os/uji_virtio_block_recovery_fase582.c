/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/virtio-block-recovery.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    nus_virtio_blk_recovery_guard guard;

    assert(nus_virtio_blk_recovery_init(&guard, 2u) == 0);
    assert(nus_virtio_blk_recovery_may_release_dma(&guard) == 0);
    assert(nus_virtio_blk_recovery_mark_timeout(&guard) == 0);
    assert(nus_virtio_blk_recovery_may_release_dma(&guard) == 0);

    /* One normal completion is not enough while another request is active. */
    assert(nus_virtio_blk_recovery_retire_completed(&guard) == 0);
    assert(nus_virtio_blk_recovery_may_release_dma(&guard) == 0);

    /* Incomplete recovery evidence must never unlock DMA buffers. */
    assert(nus_virtio_blk_recovery_confirm_quiesced(
        &guard, 1u, 1u, 1u, 0u) == -1);
    assert(nus_virtio_blk_recovery_may_release_dma(&guard) == 0);

    /* All four independent quiescence assertions are required. */
    assert(nus_virtio_blk_recovery_confirm_quiesced(
        &guard, 1u, 1u, 1u, 1u) == 0);
    assert(nus_virtio_blk_recovery_may_release_dma(&guard) == 1);

    /* Invalid transitions are rejected. */
    assert(nus_virtio_blk_recovery_retire_completed(&guard) == -1);
    assert(nus_virtio_blk_recovery_confirm_quiesced(
        &guard, 1u, 1u, 1u, 1u) == 0);

    assert(nus_virtio_blk_recovery_init(&guard, 1u) == 0);
    assert(nus_virtio_blk_recovery_retire_completed(&guard) == 0);
    assert(nus_virtio_blk_recovery_may_release_dma(&guard) == 1);
    assert(nus_virtio_blk_recovery_mark_timeout(&guard) == 0);
    assert(nus_virtio_blk_recovery_may_release_dma(&guard) == 1);

    puts("[LULUS] Phase 582 VirtIO DMA lifetime recovery guard");
    return 0;
}
