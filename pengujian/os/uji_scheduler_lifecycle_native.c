#include <assert.h>
#include <stdint.h>
#include "../../src/runtime/os/components/04-scheduler.h"

int main(void) {
    nus_scheduler scheduler;
    uint32_t selected = UINT32_C(0xA5A5A5A5);

    nus_sched_init(&scheduler);
    assert(nus_sched_validate(&scheduler));
    assert(nus_sched_remove(&scheduler, 1u) == NUS_SCHED_NOT_FOUND);
    assert(nus_sched_set_priority(&scheduler, 1u, 1u) == NUS_SCHED_NOT_FOUND);
    assert(nus_sched_set_runnable(&scheduler, 1u, 0) == NUS_SCHED_NOT_FOUND);
    assert(nus_sched_next(&scheduler, &selected) == NUS_SCHED_EMPTY);
    assert(selected == UINT32_C(0xA5A5A5A5));

    assert(nus_sched_add(&scheduler, (nus_sched_task){1u, 2u, 1u}) == NUS_SCHED_OK);
    assert(nus_sched_add(&scheduler, (nus_sched_task){2u, 2u, 1u}) == NUS_SCHED_OK);
    assert(nus_sched_add(&scheduler, (nus_sched_task){3u, 5u, 1u}) == NUS_SCHED_OK);
    assert(nus_sched_validate(&scheduler));
    assert(nus_sched_next(&scheduler, &selected) == NUS_SCHED_OK && selected == 3u);

    /* Removal keeps the cursor valid; disable the higher-priority task to
       verify that the next eligible task is selected from the adjusted table. */
    assert(nus_sched_remove(&scheduler, 1u) == NUS_SCHED_OK);
    assert(nus_sched_validate(&scheduler));
    assert(nus_sched_set_runnable(&scheduler, 3u, 0) == NUS_SCHED_OK);
    assert(nus_sched_next(&scheduler, &selected) == NUS_SCHED_OK && selected == 2u);
    assert(nus_sched_remove(&scheduler, 99u) == NUS_SCHED_NOT_FOUND);
    assert(nus_sched_remove(&scheduler, 3u) == NUS_SCHED_OK);
    assert(nus_sched_remove(&scheduler, 2u) == NUS_SCHED_OK);
    assert(nus_sched_validate(&scheduler));
    assert(scheduler.count == 0u && scheduler.cursor == 0u);

    /* Priority updates affect selection immediately; sleeping tasks are skipped. */
    assert(nus_sched_add(&scheduler, (nus_sched_task){4u, 1u, 1u}) == NUS_SCHED_OK);
    assert(nus_sched_add(&scheduler, (nus_sched_task){5u, 2u, 1u}) == NUS_SCHED_OK);
    assert(nus_sched_set_priority(&scheduler, 4u, 7u) == NUS_SCHED_OK);
    assert(nus_sched_next(&scheduler, &selected) == NUS_SCHED_OK && selected == 4u);
    assert(nus_sched_set_runnable(&scheduler, 4u, 0) == NUS_SCHED_OK);
    assert(nus_sched_next(&scheduler, &selected) == NUS_SCHED_OK && selected == 5u);
    assert(nus_sched_set_priority(&scheduler, 5u, 32u) == NUS_SCHED_INVALID);
    assert(nus_sched_set_priority(&scheduler, 99u, 1u) == NUS_SCHED_NOT_FOUND);
    assert(nus_sched_remove(&scheduler, 4u) == NUS_SCHED_OK);
    assert(nus_sched_remove(&scheduler, 5u) == NUS_SCHED_OK);

    /* Corrupted public state is rejected before a scheduler operation proceeds. */
    assert(nus_sched_add(&scheduler, (nus_sched_task){7u, 1u, 1u}) == NUS_SCHED_OK);
    scheduler.tasks[0].priority = 32u;
    assert(!nus_sched_validate(&scheduler));
    assert(nus_sched_next(&scheduler, &selected) == NUS_SCHED_INVALID);
    scheduler.tasks[0].priority = 1u;
    scheduler.cursor = 1u;
    assert(!nus_sched_validate(&scheduler));
    assert(nus_sched_set_runnable(&scheduler, 7u, 0) == NUS_SCHED_INVALID);
    scheduler.cursor = 0u;
    scheduler.tasks[0].runnable = 2u;
    assert(!nus_sched_validate(&scheduler));
    scheduler.tasks[0].runnable = 1u;
    scheduler.tasks[0].id = 0u;
    assert(!nus_sched_validate(&scheduler));

    return 0;
}
