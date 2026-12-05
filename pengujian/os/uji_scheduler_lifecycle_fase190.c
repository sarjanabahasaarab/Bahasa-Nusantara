/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_current_task_cannot_be_reaped_without_handoff(void)
{
    nusantara_os_scheduler_t scheduler;
    nusantara_os_task_t *next = 0;
    uint64_t current_id = 0u;
    nusantara_os_scheduler_init(&scheduler);
    assert(nusantara_os_scheduler_add(&scheduler, (uintptr_t)0x1000u, 0, 1u, &current_id) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_schedule(&scheduler, &next) == NUSANTARA_OS_SCHEDULER_OK);
    assert(next != 0 && next->id == current_id);
    assert(nusantara_os_scheduler_terminate(&scheduler, current_id) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_schedule(&scheduler, &next) == NUSANTARA_OS_SCHEDULER_NO_RUNNABLE_TASK);
    assert(next == 0);
    assert(nusantara_os_scheduler_release_terminated(&scheduler, current_id) == NUSANTARA_OS_SCHEDULER_INVALID_STATE);
    assert(nusantara_os_scheduler_acknowledge_switch(&scheduler, current_id) == NUSANTARA_OS_SCHEDULER_INVALID_STATE);
    assert(nusantara_os_scheduler_acknowledge_idle(&scheduler, current_id) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_release_terminated(&scheduler, current_id) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_find(&scheduler, current_id) == 0);
}

static void test_reap_after_scheduler_selects_replacement(void)
{
    nusantara_os_scheduler_t scheduler;
    nusantara_os_task_t *next = 0;
    uint64_t first = 0u, second = 0u;
    nusantara_os_scheduler_init(&scheduler);
    assert(nusantara_os_scheduler_add(&scheduler, (uintptr_t)0x1000u, 0, 1u, &first) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_add(&scheduler, (uintptr_t)0x2000u, 0, 1u, &second) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_schedule(&scheduler, &next) == NUSANTARA_OS_SCHEDULER_OK && next->id == first);
    assert(nusantara_os_scheduler_terminate(&scheduler, first) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_release_terminated(&scheduler, first) == NUSANTARA_OS_SCHEDULER_INVALID_STATE);
    assert(nusantara_os_scheduler_schedule(&scheduler, &next) == NUSANTARA_OS_SCHEDULER_OK && next->id == second);
    assert(nusantara_os_scheduler_release_terminated(&scheduler, first) == NUSANTARA_OS_SCHEDULER_INVALID_STATE);
    /* Host model: acknowledge only after the replacement context is considered active. */
    assert(nusantara_os_scheduler_acknowledge_switch(&scheduler, first) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_release_terminated(&scheduler, first) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_scheduler_find(&scheduler, first) == 0);
    assert(scheduler.count == 1u);
}

int main(void)
{
    test_current_task_cannot_be_reaped_without_handoff();
    test_reap_after_scheduler_selects_replacement();
    puts("Phase 190: scheduler current-task reclamation guard passed");
    return 0;
}
