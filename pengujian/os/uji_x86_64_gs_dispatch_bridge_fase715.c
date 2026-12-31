/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "native-syscall-gs-dispatch-bridge.h"

int main(void) {
    nusantara_os_process_manager_t manager;
    nusantara_os_scheduler_t scheduler;
    nusantara_os_task_t *current = NULL;
    nus_x86_64_syscall_cpu_local_t state;
    nus_x86_64_gs_cpu_local_abi_t abi;
    nus_x86_64_syscall_result result;
    uint64_t task_id = 0u, pid = 0u;

    nusantara_os_process_manager_init(&manager);
    nusantara_os_scheduler_init(&scheduler);
    assert(nusantara_os_scheduler_add(&scheduler, (uintptr_t)0x8000u,
        NULL, 5u, &task_id) == NUSANTARA_OS_SCHEDULER_OK);
    assert(nusantara_os_process_create(&manager, 0u, task_id, 0x1000u,
        NUSANTARA_OS_PROCESS_USER, &pid) == NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_process_mark_ready(&manager, pid) ==
        NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_process_mark_running(&manager, pid) ==
        NUSANTARA_OS_PROCESS_OK);
    assert(nusantara_os_scheduler_schedule(&scheduler, &current) ==
        NUSANTARA_OS_SCHEDULER_OK);
    assert(current != NULL && current->id == task_id);

    assert(nus_x86_64_syscall_cpu_local_init(&state, 0u,
        UINT64_C(0xffff800000100000)) == NUS_X86_64_SYSCALL_CPU_OK);
    assert(nus_x86_64_gs_cpu_local_init(&abi,
        UINT64_C(0xffff800000100000), 0u, &state) ==
        NUS_X86_64_GS_CPU_LOCAL_OK);

    /* Exercise the complete successful path: ABI -> process resolver -> dispatcher. */
    assert(nus_x86_64_syscall_gs_dispatch_bridge(&abi, &manager, &scheduler,
        current, NULL, NULL, 0x700000u, 0x401000u, 0x202u,
        NUS_X86_64_SYSCALL_PROCESS_ID, 0u, 0u, &result) ==
        NUS_X86_64_GS_BRIDGE_OK);
    assert(result.status == NUS_X86_64_SYSCALL_DISPATCH_OK);
    assert(result.value == (int64_t)pid);
    assert(state.phase == NUS_X86_64_SYSCALL_CPU_RETURN_READY);
    assert(state.current_task_id == task_id);
    assert(state.current_process_id == pid);
    assert(state.syscall_number == NUS_X86_64_SYSCALL_PROCESS_ID);
    assert(state.return_value == (int64_t)pid);
    assert(nus_x86_64_syscall_cpu_local_retire(&state) ==
        NUS_X86_64_SYSCALL_CPU_OK);

    /* Unknown syscall is still dispatched and returns the ABI's -ENOSYS. */
    assert(nus_x86_64_syscall_gs_dispatch_bridge(&abi, &manager, &scheduler,
        current, NULL, NULL, 0x700000u, 0x401000u, 0x202u,
        UINT64_C(0xffff), 0u, 0u, &result) == NUS_X86_64_GS_BRIDGE_OK);
    assert(result.status == NUS_X86_64_SYSCALL_DISPATCH_OK);
    assert(result.value == -38);
    assert(state.phase == NUS_X86_64_SYSCALL_CPU_RETURN_READY);
    assert(state.generation == 2u);
    assert(nus_x86_64_syscall_cpu_local_retire(&state) ==
        NUS_X86_64_SYSCALL_CPU_OK);

    /* A malformed user return frame is rejected before dispatch/state mutation. */
    assert(nus_x86_64_syscall_gs_dispatch_bridge(&abi, &manager, &scheduler,
        current, NULL, NULL, 0u, 0x401000u, 0x202u,
        NUS_X86_64_SYSCALL_PROCESS_ID, 0u, 0u, &result) ==
        NUS_X86_64_GS_BRIDGE_STATE_FAILURE);
    assert(state.phase == NUS_X86_64_SYSCALL_CPU_IDLE);
    assert(state.generation == 2u);
    return 0;
}
