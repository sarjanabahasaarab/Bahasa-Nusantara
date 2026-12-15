/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "process-scheduler.h"
#include "percpu.h"

/* The owner-guard test must stop before touching address-space teardown. */
nusantara_arm64_address_space_status_t nusantara_arm64_address_space_set_kernel_root(
    nusantara_arm64_address_space_manager_t *manager, uint64_t root)
{ (void)manager; (void)root; return NUSANTARA_ARM64_AS_OK; }
nusantara_arm64_address_space_status_t nusantara_arm64_address_space_switch(
    nusantara_arm64_address_space_manager_t *manager,
    nusantara_arm64_address_space_t *space)
{ (void)manager; (void)space; return NUSANTARA_ARM64_AS_OK; }
nusantara_arm64_address_space_status_t nusantara_arm64_address_space_deactivate(
    nusantara_arm64_address_space_manager_t *manager, uint64_t root)
{ (void)manager; (void)root; return NUSANTARA_ARM64_AS_OK; }
nusantara_arm64_address_space_status_t nusantara_arm64_process_bootstrap_destroy(
    nusantara_arm64_address_space_manager_t *manager,
    nusantara_arm64_process_bootstrap_t *process)
{ (void)manager; (void)process; return NUSANTARA_ARM64_AS_OK; }

int main(void)
{
    nusantara_os_scheduler_t scheduler;
    nusantara_arm64_process_scheduler_t process_scheduler = {0};
    nusantara_arm64_process_task_t running_binding = {0};
    nusantara_arm64_process_task_t terminated_binding = {0};
    nusantara_arm64_process_bootstrap_t running_process = {0};
    nusantara_arm64_process_bootstrap_t terminated_process = {0};
    _Alignas(16) nusantara_arm64_percpu_t cpu1;

    nusantara_os_scheduler_init(&scheduler);
    assert(nusantara_os_scheduler_claim_owner(&scheduler, 0u) ==
           NUSANTARA_OS_SCHEDULER_OK);

    /* A valid CPU1 context deliberately attempts to maintain CPU0's scheduler. */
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

    process_scheduler.scheduler = &scheduler;
    process_scheduler.initialized = 1u;
    process_scheduler.address_spaces = 0;

    running_binding.attached = 1u;
    running_binding.process = &running_process;
    running_process.initialized = 1u;
    scheduler.has_current = 1u;
    scheduler.current = 1u;
    scheduler.tasks[1].state = NUSANTARA_OS_TASK_RUNNING;
    scheduler.tasks[1].architecture_context = &running_binding;

    terminated_binding.attached = 1u;
    terminated_binding.exited = 1u;
    terminated_binding.process = &terminated_process;
    terminated_process.initialized = 1u;
    scheduler.tasks[0].id = 77u;
    scheduler.tasks[0].state = NUSANTARA_OS_TASK_TERMINATED;
    scheduler.tasks[0].switch_acknowledged = 1u;
    scheduler.tasks[0].architecture_context = &terminated_binding;

    /* These would dereference address_spaces if the wrong-CPU guard were absent. */
    assert(nusantara_arm64_process_scheduler_acknowledge_previous_switches(
        &process_scheduler) == NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
    assert(nusantara_arm64_process_scheduler_acknowledge_idle_current(
        &process_scheduler) == NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
    assert(nusantara_arm64_process_scheduler_reap(
        &process_scheduler, 77u) == NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);

    puts("ARM64 process scheduler owner-CPU guard: PASS");
    return 0;
}
