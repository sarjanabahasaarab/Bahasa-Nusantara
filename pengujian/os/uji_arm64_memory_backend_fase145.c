/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "memory-backend.h"

#define FRAME_COUNT 16u
#define BASE UINT64_C(0x100000)
static alignas(4096) uint8_t frames[FRAME_COUNT][NUSANTARA_OS_PAGE_SIZE];
static nusantara_os_memory_extent_t extent = { BASE, FRAME_COUNT * NUSANTARA_OS_PAGE_SIZE };
static uint8_t bitmap[(FRAME_COUNT + 3u) / 4u];
static unsigned invalidations;

static uint64_t *map_frame(void *context, uint64_t physical)
{
    uint64_t offset;
    (void)context;
    if (physical < BASE || (physical - BASE) % NUSANTARA_OS_PAGE_SIZE != 0u)
        return 0;
    offset = (physical - BASE) / NUSANTARA_OS_PAGE_SIZE;
    if (offset >= FRAME_COUNT) return 0;
    return (uint64_t *)(void *)frames[offset];
}
static void invalidate(void *context, uint64_t virtual_address)
{
    (void)context;
    assert((virtual_address & (NUSANTARA_OS_PAGE_SIZE - 1u)) == 0u);
    ++invalidations;
}
int main(void)
{
    nusantara_os_physical_frame_allocator_t pmm = {0};
    nusantara_arm64_memory_backend_t backend = {0};
    nusantara_arm64_memory_backend_platform_ops_t platform = {
        0, map_frame, invalidate
    };
    nusantara_os_vmm_ops_t ops;
    nusantara_os_vmm_t vmm = {0};
    uint64_t root, data, physical, flags;
    uint32_t mapped_flags;

    memset(frames, 0, sizeof(frames));
    assert(nusantara_os_pmm_init(&pmm, &extent, 1u, bitmap, sizeof(bitmap)) ==
           NUSANTARA_OS_PMM_OK);
    assert(nusantara_arm64_memory_backend_init(&backend, &pmm, &platform));
    ops = nusantara_arm64_memory_backend_vmm_ops(&backend);

    assert(nusantara_os_pmm_allocate(&pmm, &root) == NUSANTARA_OS_PMM_OK);
    assert(nusantara_os_vmm_init(&vmm, root, &ops) == NUSANTARA_OS_VMM_OK);
    assert(nusantara_os_pmm_allocate(&pmm, &data) == NUSANTARA_OS_PMM_OK);

    assert(nusantara_os_vmm_map(&vmm, UINT64_C(0x400000), data,
           NUSANTARA_OS_VMM_READ | NUSANTARA_OS_VMM_WRITE) ==
           NUSANTARA_OS_VMM_OK);
    assert(invalidations == 1u);
    assert(nusantara_os_vmm_lookup(&vmm, UINT64_C(0x400000) + 17u,
           &physical, &mapped_flags) == NUSANTARA_OS_VMM_OK);
    assert(physical == data + 17u);
    assert((mapped_flags & (NUSANTARA_OS_VMM_READ | NUSANTARA_OS_VMM_WRITE)) ==
           (NUSANTARA_OS_VMM_READ | NUSANTARA_OS_VMM_WRITE));
    assert(nusantara_os_vmm_unmap(&vmm, UINT64_C(0x400000)) ==
           NUSANTARA_OS_VMM_OK);
    assert(invalidations == 2u);
    assert(nusantara_os_vmm_lookup(&vmm, UINT64_C(0x400000),
           &physical, &mapped_flags) == NUSANTARA_OS_VMM_NOT_MAPPED);

    assert(nusantara_os_pmm_free(&pmm, data) == NUSANTARA_OS_PMM_OK);
    assert(nusantara_os_pmm_free_frames(&pmm) == FRAME_COUNT - 4u);
    puts("Phase 145: PMM-backed ARM64 VMM tables, mapping, lookup, unmap and TLB hook: PASS");
    return 0;
}
