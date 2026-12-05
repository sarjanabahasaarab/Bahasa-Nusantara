/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler-local.h"

static int local_valid(const nusantara_arm64_scheduler_local_t *local)
{
    return local != 0 &&
        (((uintptr_t)local & 0x0fu) == 0u) &&
        local->magic == NUSANTARA_ARM64_SCHEDULER_LOCAL_MAGIC &&
        local->version == NUSANTARA_ARM64_SCHEDULER_LOCAL_VERSION &&
        nusantara_arm64_percpu_validate(local->cpu) &&
        local->cpu->logical_id == local->logical_cpu_id &&
        local->cpu->irq_scheduler == local &&
        nusantara_os_scheduler_owner_matches(local->scheduler,
                                              local->logical_cpu_id);
}

static nusantara_arm64_scheduler_local_status_t
check_current(const nusantara_arm64_scheduler_local_t *local)
{
    nusantara_arm64_percpu_t *current;
    if (!local_valid(local))
        return NUSANTARA_ARM64_SCHEDULER_LOCAL_NOT_BOUND;
    current = nusantara_arm64_percpu_current();
    if (current == 0 || current != local->cpu ||
        current->logical_id != local->logical_cpu_id)
        return NUSANTARA_ARM64_SCHEDULER_LOCAL_WRONG_CPU;
    return NUSANTARA_ARM64_SCHEDULER_LOCAL_OK;
}

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_prepare(
    nusantara_arm64_scheduler_local_t *local,
    nusantara_arm64_percpu_t *cpu,
    nusantara_os_scheduler_t *scheduler)
{
    if (local == 0 || (((uintptr_t)local & 0x0fu) != 0u) ||
        !nusantara_arm64_percpu_validate(cpu) || scheduler == 0)
        return NUSANTARA_ARM64_SCHEDULER_LOCAL_INVALID_ARGUMENT;
    if ((cpu->flags & (NUSANTARA_ARM64_PERCPU_BOUND |
                       NUSANTARA_ARM64_PERCPU_READY)) != 0u ||
        cpu->irq_scheduler != 0)
        return NUSANTARA_ARM64_SCHEDULER_LOCAL_INVALID_STATE;

    /* The caller initializes the scheduler first; never reset a claimed instance. */
    if (nusantara_os_scheduler_claim_owner(scheduler, cpu->logical_id) !=
        NUSANTARA_OS_SCHEDULER_OK)
        return NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR;

    local->magic = NUSANTARA_ARM64_SCHEDULER_LOCAL_MAGIC;
    local->version = NUSANTARA_ARM64_SCHEDULER_LOCAL_VERSION;
    local->logical_cpu_id = cpu->logical_id;
    local->cpu = cpu;
    local->scheduler = scheduler;
    return NUSANTARA_ARM64_SCHEDULER_LOCAL_OK;
}

int nusantara_arm64_scheduler_local_validate_current(
    const nusantara_arm64_scheduler_local_t *local)
{
    return check_current(local) == NUSANTARA_ARM64_SCHEDULER_LOCAL_OK;
}

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_add(
    nusantara_arm64_scheduler_local_t *local,
    uintptr_t stack_pointer, void *architecture_context,
    uint32_t quantum, uint64_t *task_id)
{
    nusantara_os_scheduler_status_t status;
    nusantara_arm64_scheduler_local_status_t owner = check_current(local);
    if (owner != NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return owner;
    status = nusantara_os_scheduler_add(local->scheduler, stack_pointer,
        architecture_context, quantum, task_id);
    return status == NUSANTARA_OS_SCHEDULER_OK ?
        NUSANTARA_ARM64_SCHEDULER_LOCAL_OK :
        NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR;
}

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_schedule(
    nusantara_arm64_scheduler_local_t *local,
    nusantara_os_task_t **next)
{
    nusantara_os_scheduler_status_t status;
    nusantara_arm64_scheduler_local_status_t owner = check_current(local);
    if (owner != NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return owner;
    if (next == 0)
        return NUSANTARA_ARM64_SCHEDULER_LOCAL_INVALID_ARGUMENT;
    status = nusantara_os_scheduler_schedule(local->scheduler, next);
    return status == NUSANTARA_OS_SCHEDULER_OK ||
           status == NUSANTARA_OS_SCHEDULER_NO_RUNNABLE_TASK ?
        NUSANTARA_ARM64_SCHEDULER_LOCAL_OK :
        NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR;
}

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_tick(
    nusantara_arm64_scheduler_local_t *local,
    nusantara_os_task_t **next)
{
    nusantara_os_scheduler_status_t status;
    nusantara_arm64_scheduler_local_status_t owner = check_current(local);
    if (owner != NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return owner;
    if (next == 0)
        return NUSANTARA_ARM64_SCHEDULER_LOCAL_INVALID_ARGUMENT;
    status = nusantara_os_scheduler_tick(local->scheduler, next);
    return status == NUSANTARA_OS_SCHEDULER_OK ||
           status == NUSANTARA_OS_SCHEDULER_NO_RUNNABLE_TASK ?
        NUSANTARA_ARM64_SCHEDULER_LOCAL_OK :
        NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR;
}

#define LOCAL_TASK_OPERATION(name, scheduler_fn) \
nusantara_arm64_scheduler_local_status_t name( \
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id) \
{ \
    nusantara_arm64_scheduler_local_status_t owner = check_current(local); \
    if (owner != NUSANTARA_ARM64_SCHEDULER_LOCAL_OK) return owner; \
    return scheduler_fn(local->scheduler, task_id) == NUSANTARA_OS_SCHEDULER_OK ? \
        NUSANTARA_ARM64_SCHEDULER_LOCAL_OK : \
        NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR; \
}

LOCAL_TASK_OPERATION(nusantara_arm64_scheduler_local_block,
                     nusantara_os_scheduler_block)
LOCAL_TASK_OPERATION(nusantara_arm64_scheduler_local_unblock,
                     nusantara_os_scheduler_unblock)
LOCAL_TASK_OPERATION(nusantara_arm64_scheduler_local_terminate,
                     nusantara_os_scheduler_terminate)

nusantara_arm64_remote_wakeup_result_t
nusantara_arm64_scheduler_local_remote_wakeup(
    void *context, uint64_t task_id)
{
    nusantara_arm64_scheduler_local_t *local =
        (nusantara_arm64_scheduler_local_t *)context;
    const nusantara_os_task_t *task;

    if (task_id == 0u)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_DISCARD;
    if (check_current(local) != NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_RETRY;

    task = nusantara_os_scheduler_find(local->scheduler, task_id);
    if (task == 0 || task->state == NUSANTARA_OS_TASK_TERMINATED)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_DISCARD;

    if (task->state == NUSANTARA_OS_TASK_READY ||
        task->state == NUSANTARA_OS_TASK_RUNNING)
        return NUSANTARA_ARM64_REMOTE_WAKEUP_ACCEPT;

    if (task->state == NUSANTARA_OS_TASK_BLOCKED) {
        return nusantara_arm64_scheduler_local_unblock(local, task_id) ==
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ?
            NUSANTARA_ARM64_REMOTE_WAKEUP_ACCEPT :
            NUSANTARA_ARM64_REMOTE_WAKEUP_RETRY;
    }

    return NUSANTARA_ARM64_REMOTE_WAKEUP_RETRY;
}

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_acknowledge_switch(
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id)
{
    nusantara_arm64_scheduler_local_status_t owner = check_current(local);
    if (owner != NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return owner;
    return nusantara_os_scheduler_acknowledge_switch(local->scheduler, task_id) ==
        NUSANTARA_OS_SCHEDULER_OK ?
        NUSANTARA_ARM64_SCHEDULER_LOCAL_OK :
        NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR;
}

nusantara_arm64_scheduler_local_status_t
nusantara_arm64_scheduler_local_acknowledge_idle(
    nusantara_arm64_scheduler_local_t *local, uint64_t task_id)
{
    nusantara_arm64_scheduler_local_status_t owner = check_current(local);
    if (owner != NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return owner;
    return nusantara_os_scheduler_acknowledge_idle(local->scheduler, task_id) ==
        NUSANTARA_OS_SCHEDULER_OK ?
        NUSANTARA_ARM64_SCHEDULER_LOCAL_OK :
        NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR;
}

LOCAL_TASK_OPERATION(nusantara_arm64_scheduler_local_release_terminated,
                     nusantara_os_scheduler_release_terminated)
