#include "04-scheduler.h"

void nus_sched_init(nus_scheduler *s) {
    if (s == NULL) return;
    s->count = 0u;
    s->cursor = 0u;
}

nus_sched_status nus_sched_add(nus_scheduler *s, nus_sched_task t) {
    if (s == NULL || t.id == 0u || t.priority > 31u ||
        s->count > NUS_SCHED_MAX_TASKS) return NUS_SCHED_INVALID;
    if (s->count == NUS_SCHED_MAX_TASKS) return NUS_SCHED_FULL;
    for (size_t i = 0u; i < s->count; ++i) {
        if (s->tasks[i].id == t.id) return NUS_SCHED_INVALID;
    }
    t.runnable = (uint8_t)(t.runnable != 0u);
    s->tasks[s->count++] = t;
    if (s->count == 1u) s->cursor = 0u;
    return NUS_SCHED_OK;
}

nus_sched_status nus_sched_set_runnable(nus_scheduler *s, uint32_t id, int runnable) {
    if (s == NULL || id == 0u || s->count > NUS_SCHED_MAX_TASKS)
        return NUS_SCHED_INVALID;
    for (size_t i = 0u; i < s->count; ++i) {
        if (s->tasks[i].id == id) {
            s->tasks[i].runnable = (uint8_t)(runnable != 0);
            return NUS_SCHED_OK;
        }
    }
    return NUS_SCHED_INVALID;
}

nus_sched_status nus_sched_next(nus_scheduler *s, uint32_t *id) {
    size_t best = NUS_SCHED_MAX_TASKS;
    uint8_t best_priority = 0u;
    if (s == NULL || id == NULL || s->count > NUS_SCHED_MAX_TASKS)
        return NUS_SCHED_INVALID;
    if (s->count == 0u) return NUS_SCHED_EMPTY;

    /* Scan cyclically: the first task at the highest priority wins each tie. */
    const size_t start = s->cursor < s->count ? s->cursor : 0u;
    for (size_t offset = 0u; offset < s->count; ++offset) {
        const size_t i = (start + offset) % s->count;
        const nus_sched_task *candidate = &s->tasks[i];
        if (candidate->runnable != 0u &&
            (best == NUS_SCHED_MAX_TASKS || candidate->priority > best_priority)) {
            best = i;
            best_priority = candidate->priority;
        }
    }
    if (best == NUS_SCHED_MAX_TASKS) return NUS_SCHED_EMPTY;
    *id = s->tasks[best].id;
    s->cursor = (best + 1u) % s->count;
    return NUS_SCHED_OK;
}
