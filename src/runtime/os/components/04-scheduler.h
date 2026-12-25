#ifndef NUSANTARA_COMPONENT_04_SCHEDULER_H
#define NUSANTARA_COMPONENT_04_SCHEDULER_H

#include <stddef.h>
#include <stdint.h>

#define NUS_SCHED_MAX_TASKS 64u
#define NUS_SCHED_MAX_PRIORITY 31u

typedef struct {
    uint32_t id;
    uint8_t priority;
    uint8_t runnable;
} nus_sched_task;

typedef struct {
    nus_sched_task tasks[NUS_SCHED_MAX_TASKS];
    size_t count;
    size_t cursor;
} nus_scheduler;

typedef enum {
    NUS_SCHED_OK = 0,
    NUS_SCHED_FULL = -1,
    NUS_SCHED_INVALID = -2,
    NUS_SCHED_EMPTY = -3,
    NUS_SCHED_NOT_FOUND = -4
} nus_sched_status;

/* These operations manage a bounded selection table; they do not context-switch. */
void nus_sched_init(nus_scheduler *scheduler);
int nus_sched_validate(const nus_scheduler *scheduler);
nus_sched_status nus_sched_add(nus_scheduler *scheduler, nus_sched_task task);
nus_sched_status nus_sched_remove(nus_scheduler *scheduler, uint32_t task_id);
nus_sched_status nus_sched_set_priority(nus_scheduler *scheduler, uint32_t task_id,
                                        uint8_t priority);
nus_sched_status nus_sched_set_runnable(nus_scheduler *scheduler, uint32_t task_id,
                                        int runnable);
nus_sched_status nus_sched_next(nus_scheduler *scheduler, uint32_t *task_id);

#endif
