/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/x86-pmm-guard.h"

#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define WORKERS 6u
#define ITERATIONS 3000u

typedef struct irq_observation {
    unsigned int disabled;
    unsigned int saves;
    unsigned int restores;
} irq_observation_t;

static _Thread_local irq_observation_t local_irq;
static nusantara_os_physical_frame_allocator_t pmm;

static uint64_t irq_save(void *context)
{
    uint64_t previous;
    (void)context;
    previous = (uint64_t)local_irq.disabled;
    local_irq.disabled = 1u;
    ++local_irq.saves;
    return previous;
}

static void irq_restore(void *context, uint64_t flags)
{
    (void)context;
    local_irq.disabled = (unsigned int)flags;
    ++local_irq.restores;
}

static void *worker(void *unused)
{
    unsigned int i;
    (void)unused;

    for (i = 0u; i < ITERATIONS; ++i) {
        uint64_t physical = 0u;
        assert(nusantara_os_pmm_allocate(&pmm, &physical) ==
               NUSANTARA_OS_PMM_OK);
        assert(physical >= UINT64_C(0x100000));
        assert(physical < UINT64_C(0x500000));
        assert(nusantara_os_pmm_free(&pmm, physical) ==
               NUSANTARA_OS_PMM_OK);
        assert(local_irq.disabled == 0u);
    }

    assert(local_irq.saves == ITERATIONS * 2u);
    assert(local_irq.restores == ITERATIONS * 2u);
    return NULL;
}

int main(void)
{
    const nusantara_os_memory_extent_t extent = {
        UINT64_C(0x100000), UINT64_C(0x400000)
    };
    uint8_t bitmap[256];
    nus_x86_64_pmm_guard_t guard = {0};
    pthread_t threads[WORKERS];
    unsigned int i;

    memset(&pmm, 0, sizeof(pmm));
    memset(bitmap, 0xFF, sizeof(bitmap));

    assert(nusantara_os_pmm_init(&pmm, &extent, 1u, bitmap,
                                 sizeof(bitmap)) == NUSANTARA_OS_PMM_OK);
    assert(nus_x86_64_pmm_guard_init(
        &guard, &pmm, NULL, irq_save, irq_restore) == 0);
    assert(guard.initialized == 1u && guard.installed == 1u);
    assert(nus_x86_64_pmm_guard_init(
        &guard, &pmm, NULL, irq_save, irq_restore) != 0);

    for (i = 0u; i < WORKERS; ++i)
        assert(pthread_create(&threads[i], NULL, worker, NULL) == 0);
    for (i = 0u; i < WORKERS; ++i)
        assert(pthread_join(threads[i], NULL) == 0);

    assert(nusantara_os_pmm_free_frames(&pmm) == 1024u);
    assert(nusantara_os_pmm_total_frames(&pmm) == 1024u);
    assert(__atomic_load_n(&guard.lock.held, __ATOMIC_RELAXED) == 0u);

    puts("[LULUS] Phase 666 x86_64 IRQ-safe PMM guard contention.");
    return 0;
}
