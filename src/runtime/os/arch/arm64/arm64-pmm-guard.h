/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_PMM_GUARD_H
#define NUSANTARA_ARM64_PMM_GUARD_H

#include <stdint.h>
#include "../../memory/physical-frame-allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nusantara_arm64_pmm_guard {
    uint32_t held;
    uint8_t initialized;
    uint8_t installed;
} nusantara_arm64_pmm_guard_t;

/*
 * Initialize on the bootstrap PE at EL1 while the PMM is quiescent.
 * The guard masks local IRQ exceptions before spinning and restores the
 * caller's complete prior DAIF value after releasing the shared lock.
 * FIQ/SError handlers must not call into this PMM guard.
 */
int nusantara_arm64_pmm_guard_init(
    nusantara_arm64_pmm_guard_t *guard,
    nusantara_os_physical_frame_allocator_t *allocator);

#ifdef __cplusplus
}
#endif
#endif
