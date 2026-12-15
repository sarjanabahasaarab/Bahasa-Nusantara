/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler-local.h"
#include <stdio.h>

static int fail(const char *message)
{
    fprintf(stderr, "Phase 185 ARM64 per-CPU scheduler: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    static nusantara_arm64_percpu_t cpu0, cpu1;
    static nusantara_arm64_scheduler_local_t local0, local1, duplicate_local;
    static nusantara_os_scheduler_t scheduler0, scheduler1;
    static int router0, router1, syscall0, syscall1;
    _Alignas(16) static unsigned char stack0[1024], stack1[1024];
    _Alignas(16) static unsigned char replacement_stack[1024], wake_stack[1024];
    uint64_t replacement0 = 0u;
    uint64_t task0 = 0u, task1 = 0u, wake_task = 0u;
    nusantara_os_task_t *next = 0;

    if (nusantara_arm64_percpu_prepare(&cpu0, 0u) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_prepare(&cpu1, 1u) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("per-CPU prepare failed");

    nusantara_os_scheduler_init(&scheduler0);
    nusantara_os_scheduler_init(&scheduler1);
    if (nusantara_arm64_scheduler_local_prepare(&local0, &cpu0, &scheduler0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_prepare(&local1, &cpu1, &scheduler1) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return fail("scheduler ownership claim failed");
    if (nusantara_arm64_scheduler_local_prepare(&duplicate_local, &cpu1, &scheduler0) !=
        NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR)
        return fail("a scheduler instance was claimed by a second CPU");

    if (nusantara_arm64_percpu_bind(&cpu0, &router0, &local0, &syscall0,
            (uintptr_t)(stack0 + sizeof(stack0))) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_bind(&cpu1, &router1, &local1, &syscall1,
            (uintptr_t)(stack1 + sizeof(stack1))) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_percpu_mark_ready(&cpu1) != NUSANTARA_ARM64_PERCPU_OK)
        return fail("per-CPU scheduler binding failed");

    if (nusantara_arm64_percpu_set_current(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        !nusantara_arm64_scheduler_local_validate_current(&local0) ||
        nusantara_arm64_scheduler_local_add(&local0,
            (uintptr_t)(stack0 + sizeof(stack0)), 0, 3u, &task0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_schedule(&local0, &next) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        next == 0 || next->id != task0 ||
        nusantara_arm64_scheduler_local_add(&local1,
            (uintptr_t)(stack1 + sizeof(stack1)), 0, 3u, &task1) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_WRONG_CPU)
        return fail("CPU0 ownership or isolation check failed");

    if (nusantara_arm64_percpu_set_current(&cpu1) != NUSANTARA_ARM64_PERCPU_OK ||
        !nusantara_arm64_scheduler_local_validate_current(&local1) ||
        nusantara_arm64_scheduler_local_add(&local1,
            (uintptr_t)(stack1 + sizeof(stack1)), 0, 3u, &task1) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_schedule(&local1, &next) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        next == 0 || next->id != task1 ||
        scheduler0.tasks[scheduler0.current].id != task0)
        return fail("CPU1 ownership or independent run queue failed");

    if (nusantara_os_scheduler_claim_owner(&scheduler0, 1u) !=
        NUSANTARA_OS_SCHEDULER_INVALID_STATE)
        return fail("one scheduler instance was claimed by two CPUs");

    if (nusantara_arm64_percpu_set_current(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_scheduler_local_add(&local0,
            (uintptr_t)(wake_stack + sizeof(wake_stack)), 0, 3u, &wake_task) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_block(&local0, wake_task) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_percpu_set_current(&cpu1) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_scheduler_local_remote_wakeup(&local0, wake_task) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_RETRY ||
        scheduler0.tasks[1].state != NUSANTARA_OS_TASK_BLOCKED ||
        nusantara_arm64_percpu_set_current(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_scheduler_local_remote_wakeup(&local0, wake_task) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_ACCEPT ||
        nusantara_os_scheduler_find(&scheduler0, wake_task)->state !=
            NUSANTARA_OS_TASK_READY ||
        nusantara_arm64_scheduler_local_remote_wakeup(&local0, wake_task) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_ACCEPT ||
        nusantara_arm64_scheduler_local_remote_wakeup(&local0, UINT64_MAX) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_DISCARD ||
        nusantara_arm64_scheduler_local_terminate(&local0, wake_task) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_release_terminated(&local0, wake_task) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return fail("owner-CPU remote wakeup adapter lifecycle failed");

    if (nusantara_arm64_scheduler_local_block(&local0, task0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_unblock(&local0, task0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_terminate(&local0, task0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_remote_wakeup(&local0, task0) !=
            NUSANTARA_ARM64_REMOTE_WAKEUP_DISCARD ||
        nusantara_arm64_scheduler_local_release_terminated(&local0, task0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_SCHEDULER_ERROR ||
        nusantara_arm64_scheduler_local_add(&local0,
            (uintptr_t)(replacement_stack + sizeof(replacement_stack)), 0, 3u, &replacement0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_schedule(&local0, &next) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        next == 0 || next->id != replacement0 ||
        nusantara_arm64_percpu_set_current(&cpu1) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_scheduler_local_acknowledge_switch(&local0, task0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_WRONG_CPU ||
        nusantara_arm64_percpu_set_current(&cpu0) != NUSANTARA_ARM64_PERCPU_OK ||
        nusantara_arm64_scheduler_local_acknowledge_switch(&local0, task0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_release_terminated(&local0, task0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return fail("CPU-local task lifecycle wrappers failed");

    if (nusantara_arm64_scheduler_local_terminate(&local0, replacement0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_acknowledge_idle(&local0, replacement0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK ||
        nusantara_arm64_scheduler_local_release_terminated(&local0, replacement0) !=
            NUSANTARA_ARM64_SCHEDULER_LOCAL_OK)
        return fail("CPU-local idle-stack reclamation acknowledgement failed");

    puts("Phase 185 ARM64 per-CPU scheduler: PASS");
    return 0;
}
