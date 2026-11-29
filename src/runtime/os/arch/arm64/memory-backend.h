/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_MEMORY_BACKEND_H
#define NUSANTARA_ARM64_MEMORY_BACKEND_H
#include <stdint.h>
#include "virtual-memory-manager.h"
#include "../../memory/physical-frame-allocator.h"

typedef struct nusantara_arm64_memory_backend_platform_ops {
    void *context;
    uint64_t *(*map_frame)(void *context, uint64_t physical_address);
    void (*invalidate_page)(void *context, uint64_t virtual_address);
} nusantara_arm64_memory_backend_platform_ops_t;

typedef struct nusantara_arm64_memory_backend {
    nusantara_os_physical_frame_allocator_t *physical_allocator;
    nusantara_arm64_memory_backend_platform_ops_t platform;
    uint8_t initialized;
} nusantara_arm64_memory_backend_t;

/* Connects PMM-owned frames to the architecture-neutral VMM callbacks.
 * Platform map_frame must return a writable kernel alias for the whole frame.
 * This adapter does not enable the MMU or establish a permanent direct map.
 */
int nusantara_arm64_memory_backend_init(
    nusantara_arm64_memory_backend_t *backend,
    nusantara_os_physical_frame_allocator_t *physical_allocator,
    const nusantara_arm64_memory_backend_platform_ops_t *platform_ops);
nusantara_os_vmm_ops_t nusantara_arm64_memory_backend_vmm_ops(
    nusantara_arm64_memory_backend_t *backend);
#endif
