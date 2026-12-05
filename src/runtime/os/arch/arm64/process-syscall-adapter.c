/* SPDX-License-Identifier: Apache-2.0 */
#include "process-syscall-adapter.h"

#include <stdint.h>

/*
 * These callbacks run after an EL0 exception has entered the currently
 * executing task's kernel stack. That makes this a valid post-ERET point to
 * acknowledge any terminated task that was switched out before this task ran.
 */
static int adapter_acknowledge_previous_switches(
    nusantara_arm64_process_syscall_adapter_t *adapter)
{
    return adapter != 0 && adapter->initialized &&
        nusantara_arm64_process_scheduler_acknowledge_previous_switches(
            adapter->process_scheduler) ==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_OK;
}

static int adapter_validate(void *context, uintptr_t address, size_t length)
{
    nusantara_arm64_process_syscall_adapter_t *adapter =
        (nusantara_arm64_process_syscall_adapter_t *)context;
    if (adapter == 0 || !adapter->initialized ||
        adapter->validate_user_range == 0 ||
        !adapter_acknowledge_previous_switches(adapter))
        return 0;
    return adapter->validate_user_range(
        adapter->io_context, address, length);
}

static int64_t adapter_write(void *context, uintptr_t address, size_t length)
{
    nusantara_arm64_process_syscall_adapter_t *adapter =
        (nusantara_arm64_process_syscall_adapter_t *)context;
    if (adapter == 0 || !adapter->initialized || adapter->write == 0 ||
        !adapter_acknowledge_previous_switches(adapter))
        return NUSANTARA_ARM64_SYSCALL_EFAULT;
    return adapter->write(adapter->io_context, address, length);
}

static int64_t adapter_getpid(void *context)
{
    nusantara_arm64_process_syscall_adapter_t *adapter =
        (nusantara_arm64_process_syscall_adapter_t *)context;
    uint64_t process_id = 0u;
    if (adapter == 0 || !adapter->initialized ||
        !adapter_acknowledge_previous_switches(adapter) ||
        nusantara_arm64_process_scheduler_current_process_id(
            adapter->process_scheduler, &process_id) !=
            NUSANTARA_ARM64_PROCESS_SCHEDULER_OK)
        return NUSANTARA_ARM64_SYSCALL_EFAULT;
    return (int64_t)process_id;
}

static nusantara_arm64_exception_frame_t *adapter_yield_frame(
    void *context, nusantara_arm64_exception_frame_t *current)
{
    nusantara_arm64_process_syscall_adapter_t *adapter =
        (nusantara_arm64_process_syscall_adapter_t *)context;
    nusantara_arm64_exception_frame_t *selected = 0;
    if (adapter == 0 || !adapter->initialized ||
        !adapter_acknowledge_previous_switches(adapter) ||
        nusantara_arm64_process_scheduler_yield(
            adapter->process_scheduler, current, &selected) !=
            NUSANTARA_ARM64_PROCESS_SCHEDULER_OK)
        return 0;
    return selected;
}

static nusantara_arm64_exception_frame_t *adapter_exit_frame(
    void *context, nusantara_arm64_exception_frame_t *current, int status)
{
    nusantara_arm64_process_syscall_adapter_t *adapter =
        (nusantara_arm64_process_syscall_adapter_t *)context;
    nusantara_arm64_exception_frame_t *selected = 0;
    nusantara_arm64_process_scheduler_status_t result;
    if (adapter == 0 || !adapter->initialized ||
        !adapter_acknowledge_previous_switches(adapter))
        return 0;
    result = nusantara_arm64_process_scheduler_exit(
        adapter->process_scheduler, current, (int64_t)status, &selected);
    if (result == NUSANTARA_ARM64_PROCESS_SCHEDULER_OK)
        return selected;
    if (result == NUSANTARA_ARM64_PROCESS_SCHEDULER_NO_RUNNABLE &&
        adapter->idle_frame != 0)
        return adapter->idle_frame;
    return 0;
}

int nusantara_arm64_process_syscall_adapter_init(
    nusantara_arm64_process_syscall_adapter_t *adapter,
    nusantara_arm64_process_scheduler_t *scheduler,
    nusantara_arm64_user_syscall_ops_t *ops,
    nusantara_arm64_exception_frame_t *idle_frame)
{
    if (adapter == 0 || adapter->initialized != 0u ||
        scheduler == 0 || !scheduler->initialized ||
        ops == 0 || ops->validate_user_range == 0 || ops->write == 0 ||
        /* Do not wrap an already adapted callback table a second time. */
        ops->validate_user_range == adapter_validate ||
        ops->write == adapter_write)
        return 0;
    if (idle_frame != 0 &&
        ((((uintptr_t)idle_frame & 15u) != 0u) ||
         idle_frame->elr_el1 == 0u ||
         (idle_frame->spsr_el1 & 0x0fu) != 0x05u))
        return 0;

    adapter->process_scheduler = scheduler;
    adapter->io_context = ops->context;
    adapter->validate_user_range = ops->validate_user_range;
    adapter->write = ops->write;
    adapter->idle_frame = idle_frame;
    adapter->initialized = 1u;

    ops->context = adapter;
    ops->validate_user_range = adapter_validate;
    ops->write = adapter_write;
    ops->exit = 0;
    ops->yield = 0;
    ops->exit_frame = adapter_exit_frame;
    ops->yield_frame = adapter_yield_frame;
    ops->getpid = adapter_getpid;
    return 1;
}
