/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "process-scheduler.h"
#include "percpu.h"

nusantara_arm64_address_space_status_t nusantara_arm64_address_space_destroy(
    nusantara_arm64_address_space_manager_t *manager,
    nusantara_arm64_address_space_t *space)
{
    (void)manager;
    if (!space) return NUSANTARA_ARM64_AS_INVALID_ARGUMENT;
    space->initialized = 0u;
    return NUSANTARA_ARM64_AS_OK;
}

int main(void)
{
    nusantara_os_scheduler_t scheduler;
    nusantara_arm64_address_space_manager_t spaces = {0};
    nusantara_arm64_process_scheduler_t process_scheduler = {0};
    nusantara_arm64_process_bootstrap_t process = {0};
    nusantara_arm64_process_bootstrap_t duplicate_process = {0};
    nusantara_arm64_process_task_t binding = {0};
    nusantara_arm64_process_task_t duplicate_binding = {0};
    _Alignas(16) nusantara_arm64_percpu_t cpu0;
    _Alignas(16) nusantara_arm64_percpu_t cpu1;
    _Alignas(16) nusantara_arm64_exception_frame_t frame1 = {0};
    _Alignas(16) nusantara_arm64_exception_frame_t frame2 = {0};
    uint64_t pid = UINT64_C(0xfeedface);

    nusantara_os_scheduler_init(&scheduler);
    process_scheduler.scheduler = &scheduler;
    process_scheduler.address_spaces = &spaces;
    process_scheduler.initialized = 1u;

    process.process_id = 41u;
    process.initialized = 1u;
    process.initial_frame = &frame1;
    process.address_space.initialized = 1u;
    process.address_space.manager = &spaces;

    scheduler.tasks[0].id = 1u;
    scheduler.tasks[0].state = NUSANTARA_OS_TASK_READY;
    scheduler.tasks[0].saved_stack_pointer = (uintptr_t)&frame1;
    assert(nusantara_arm64_process_scheduler_attach(
        &process_scheduler, &scheduler.tasks[0], &binding, &process) ==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);

    duplicate_process.process_id = 41u;
    duplicate_process.initialized = 1u;
    duplicate_process.initial_frame = &frame2;
    duplicate_process.address_space.initialized = 1u;
    duplicate_process.address_space.manager = &spaces;
    scheduler.tasks[1].id = 2u;
    scheduler.tasks[1].state = NUSANTARA_OS_TASK_READY;
    scheduler.tasks[1].saved_stack_pointer = (uintptr_t)&frame2;
    assert(nusantara_arm64_process_scheduler_attach(
        &process_scheduler, &scheduler.tasks[1], &duplicate_binding,
        &duplicate_process) ==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);

    scheduler.has_current = 1u;
    scheduler.current = 0u;
    scheduler.tasks[0].state = NUSANTARA_OS_TASK_RUNNING;
    assert(nusantara_arm64_process_scheduler_current_process_id(
        &process_scheduler, &pid) ==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
    assert(pid == UINT64_C(0xfeedface));

    assert(nusantara_os_scheduler_claim_owner(&scheduler, 0u) ==
           NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_arm64_percpu_prepare(&cpu0, 0u) ==
           NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_bind(
        &cpu0, (void *)(uintptr_t)0x1000u,
        (void *)(uintptr_t)0x2000u, (void *)(uintptr_t)0x3000u,
        (uintptr_t)0x8000u) == NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_mark_ready(&cpu0) ==
           NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_set_current(&cpu0) ==
           NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_process_scheduler_current_process_id(
        &process_scheduler, &pid) ==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);
    assert(pid == 41u);

    binding.exited = 1u;
    pid = UINT64_C(0xfeedface);
    assert(nusantara_arm64_process_scheduler_current_process_id(
        &process_scheduler, &pid) ==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
    assert(pid == UINT64_C(0xfeedface));
    binding.exited = 0u;

    scheduler.tasks[0].state = NUSANTARA_OS_TASK_READY;
    assert(nusantara_arm64_process_scheduler_current_process_id(
        &process_scheduler, &pid) ==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
    scheduler.tasks[0].state = NUSANTARA_OS_TASK_RUNNING;

    assert(nusantara_arm64_percpu_prepare(&cpu1, 1u) ==
           NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_bind(
        &cpu1, (void *)(uintptr_t)0x1000u,
        (void *)(uintptr_t)0x2000u, (void *)(uintptr_t)0x3000u,
        (uintptr_t)0x8000u) == NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_mark_ready(&cpu1) ==
           NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_set_current(&cpu1) ==
           NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_process_scheduler_current_process_id(
        &process_scheduler, &pid) ==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
    assert(pid == UINT64_C(0xfeedface));

    assert(nusantara_arm64_process_bootstrap_destroy(&spaces, &process) ==
           NUSANTARA_ARM64_AS_OK);
    assert(process.process_id == 0u);
    assert(process.initialized == 0u);

    puts("ARM64 active process identity and PID uniqueness: PASS");
    return 0;
}
