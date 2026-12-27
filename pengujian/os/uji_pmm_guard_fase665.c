/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/memory/physical-frame-allocator.h"
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define WORKERS 8u
#define ITERATIONS 2000u

static pthread_mutex_t pmm_mutex = PTHREAD_MUTEX_INITIALIZER;
static nusantara_os_physical_frame_allocator_t pmm;
static int fail_guard_acquire;

static int guard_acquire(void *context, uintptr_t *token) {
    if (token == 0 || fail_guard_acquire) return -1;
    *token = (uintptr_t)0xA55Au;
    return pthread_mutex_lock((pthread_mutex_t *)context);
}
static void guard_release(void *context, uintptr_t token) {
    assert(token == (uintptr_t)0xA55Au);
    assert(pthread_mutex_unlock((pthread_mutex_t *)context) == 0);
}

static void *worker(void *unused) {
    unsigned int i;
    (void)unused;
    for (i = 0u; i < ITERATIONS; ++i) {
        uint64_t address = 0u;
        assert(nusantara_os_pmm_allocate(&pmm, &address) == NUSANTARA_OS_PMM_OK);
        assert(address >= UINT64_C(0x100000));
        assert(address < UINT64_C(0x500000));
        assert((address & UINT64_C(0xFFF)) == 0u);
        assert(nusantara_os_pmm_free(&pmm, address) == NUSANTARA_OS_PMM_OK);
    }
    return 0;
}

int main(void) {
    const nusantara_os_memory_extent_t extent = {
        UINT64_C(0x100000), UINT64_C(0x400000)
    };
    uint8_t bitmap[256];
    pthread_t threads[WORKERS];
    unsigned int i;

    memset(&pmm, 0, sizeof(pmm));
    memset(bitmap, 0xFF, sizeof(bitmap));
    assert(nusantara_os_pmm_init(&pmm, &extent, 1u, bitmap, sizeof(bitmap)) ==
           NUSANTARA_OS_PMM_OK);
    assert(nusantara_os_pmm_set_guard(&pmm, &pmm_mutex,
           guard_acquire, guard_release) == NUSANTARA_OS_PMM_OK);
    assert(nusantara_os_pmm_set_guard(&pmm, &pmm_mutex,
           guard_acquire, guard_release) == NUSANTARA_OS_PMM_ALREADY_ALLOCATED);
    assert(nusantara_os_pmm_set_guard(&pmm, &pmm_mutex,
           guard_acquire, 0) == NUSANTARA_OS_PMM_INVALID_ARGUMENT);

    for (i = 0u; i < WORKERS; ++i)
        assert(pthread_create(&threads[i], 0, worker, 0) == 0);
    for (i = 0u; i < WORKERS; ++i)
        assert(pthread_join(threads[i], 0) == 0);

    {
        nusantara_os_pmm_frame_counts_t counts = {0u, 0u};
        assert(nusantara_os_pmm_get_frame_counts(&pmm, &counts) ==
               NUSANTARA_OS_PMM_OK);
        assert(counts.total_frames == 1024u && counts.free_frames == 1024u);
        fail_guard_acquire = 1;
        counts.total_frames = UINT64_C(0x1111);
        counts.free_frames = UINT64_C(0x2222);
        assert(nusantara_os_pmm_get_frame_counts(&pmm, &counts) ==
               NUSANTARA_OS_PMM_GUARD_FAILURE);
        assert(counts.total_frames == UINT64_C(0x1111));
        assert(counts.free_frames == UINT64_C(0x2222));
        fail_guard_acquire = 0;
    }
    assert(nusantara_os_pmm_free_frames(&pmm) == 1024u);
    assert(nusantara_os_pmm_total_frames(&pmm) == 1024u);
    assert(nusantara_os_pmm_allocate_contiguous(&pmm, 4u, &(uint64_t){0}) ==
           NUSANTARA_OS_PMM_OK);
    puts("[LULUS] Phase 672 PMM count snapshot reports guard failure without changing output.");
    puts("[LULUS] Phase 665 PMM guard serializes concurrent allocation/free.");
    return 0;
}
