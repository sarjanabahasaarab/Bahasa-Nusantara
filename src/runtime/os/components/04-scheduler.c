#include "04-scheduler.h"

int nus_sched_validate(const nus_scheduler *s) {
    size_t i, j;
    if (s == NULL || s->count > NUS_SCHED_MAX_TASKS) return 0;
    if (s->count == 0u) return s->cursor == 0u;
    if (s->cursor >= s->count) return 0;
    for (i = 0u; i < s->count; ++i) {
        if (s->tasks[i].id == 0u ||
            s->tasks[i].priority > NUS_SCHED_MAX_PRIORITY ||
            s->tasks[i].runnable > 1u) return 0;
        for (j = 0u; j < i; ++j) {
            if (s->tasks[j].id == s->tasks[i].id) return 0;
        }
    }
    return 1;
}

void nus_sched_init(nus_scheduler *s) {
    if (s == NULL) return;
    s->count = 0u;
    s->cursor = 0u;
}

nus_sched_status nus_sched_add(nus_scheduler *s, nus_sched_task t) {
    if (s == NULL || t.id == 0u || t.priority > NUS_SCHED_MAX_PRIORITY ||
        !nus_sched_validate(s)) return NUS_SCHED_INVALID;
    if (s->count == NUS_SCHED_MAX_TASKS) return NUS_SCHED_FULL;
    for (size_t i = 0u; i < s->count; ++i) {
        if (s->tasks[i].id == t.id) return NUS_SCHED_INVALID;
    }
    t.runnable = (uint8_t)(t.runnable != 0u);
    s->tasks[s->count++] = t;
    if (s->count == 1u) s->cursor = 0u;
    return NUS_SCHED_OK;
}

nus_sched_status nus_sched_remove(nus_scheduler *s, uint32_t id) {
    size_t index;
    if (!nus_sched_validate(s) || id == 0u) return NUS_SCHED_INVALID;
    for (index = 0u; index < s->count; ++index) {
        if (s->tasks[index].id == id) break;
    }
    if (index == s->count) return NUS_SCHED_NOT_FOUND;

    for (size_t i = index; i + 1u < s->count; ++i)
        s->tasks[i] = s->tasks[i + 1u];
    --s->count;
    if (s->count == 0u) {
        s->cursor = 0u;
    } else if (index < s->cursor) {
        --s->cursor;
    } else if (index == s->cursor && s->cursor >= s->count) {
        s->cursor = 0u;
    }
    return NUS_SCHED_OK;
}

nus_sched_status nus_sched_set_priority(nus_scheduler *s, uint32_t id,
                                        uint8_t priority) {
    if (!nus_sched_validate(s) || id == 0u ||
        priority > NUS_SCHED_MAX_PRIORITY) return NUS_SCHED_INVALID;
    for (size_t i = 0u; i < s->count; ++i) {
        if (s->tasks[i].id == id) {
            s->tasks[i].priority = priority;
            return NUS_SCHED_OK;
        }
    }
    return NUS_SCHED_NOT_FOUND;
}

nus_sched_status nus_sched_set_runnable(nus_scheduler *s, uint32_t id,
                                        int runnable) {
    if (!nus_sched_validate(s) || id == 0u) return NUS_SCHED_INVALID;
    for (size_t i = 0u; i < s->count; ++i) {
        if (s->tasks[i].id == id) {
            s->tasks[i].runnable = (uint8_t)(runnable != 0);
            return NUS_SCHED_OK;
        }
    }
    return NUS_SCHED_NOT_FOUND;
}

nus_sched_status nus_sched_next(nus_scheduler *s, uint32_t *id) {
    size_t best = NUS_SCHED_MAX_TASKS;
    uint8_t best_priority = 0u;
    if (id == NULL || !nus_sched_validate(s)) return NUS_SCHED_INVALID;
    if (s->count == 0u) return NUS_SCHED_EMPTY;

    /* Scan cyclically: the first task at the highest priority wins each tie. */
    for (size_t offset = 0u; offset < s->count; ++offset) {
        const size_t i = (s->cursor + offset) % s->count;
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
