/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-syscall-packet-slot.h"
int main(void) {
    nus_x86_64_syscall_packet_slot_t slot;
    nus_x86_64_syscall_c_call_packet_t packet = {0};
    uint64_t generation = 0u;
    assert(nus_x86_64_syscall_packet_slot_init(&slot) == NUS_X86_64_SYSCALL_PACKET_SLOT_OK);
    packet.magic = NUS_X86_64_SYSCALL_C_PACKET_MAGIC;
    packet.abi_version = NUS_X86_64_SYSCALL_C_PACKET_ABI_VERSION;
    packet.packet_size = sizeof(packet);
    packet.abi = (const nus_x86_64_gs_cpu_local_abi_t *)(uintptr_t)0x1000u;
    packet.manager = (const nusantara_os_process_manager_t *)(uintptr_t)0x2000u;
    packet.scheduler = (const nusantara_os_scheduler_t *)(uintptr_t)0x3000u;
    packet.current_task = (const nusantara_os_task_t *)(uintptr_t)0x4000u;
    packet.out_result = (nus_x86_64_syscall_result *)(uintptr_t)0x5000u;
    assert(nus_x86_64_syscall_packet_slot_prepare(&slot, &packet, &generation) == NUS_X86_64_SYSCALL_PACKET_SLOT_OK);
    assert(generation == 1u && slot.phase == NUS_X86_64_SYSCALL_PACKET_SLOT_IN_FLIGHT);
    assert(slot.packet.magic == packet.magic && slot.packet.current_task == packet.current_task);
    assert(nus_x86_64_syscall_packet_slot_prepare(&slot, &packet, &generation) == NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE);
    /* Phase 839/840: invalid enum values must be rejected without any slot mutation. */
    {
        nus_x86_64_syscall_packet_slot_t before;
        memcpy(&before, &slot, sizeof(before));
        assert(nus_x86_64_syscall_packet_slot_complete(
            &slot, generation, (nus_x86_64_syscall_c_adapter_status)-1) ==
            NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE);
        assert(memcmp(&slot, &before, sizeof(slot)) == 0);
        assert(nus_x86_64_syscall_packet_slot_complete(
            &slot, generation,
            (nus_x86_64_syscall_c_adapter_status)(NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE + 1)) ==
            NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE);
        assert(memcmp(&slot, &before, sizeof(slot)) == 0);
    }
    assert(nus_x86_64_syscall_packet_slot_complete(&slot, generation + 1u, NUS_X86_64_SYSCALL_C_ADAPTER_OK) == NUS_X86_64_SYSCALL_PACKET_SLOT_STALE_GENERATION);
    assert(nus_x86_64_syscall_packet_slot_retire(&slot, generation) == NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE);
    assert(nus_x86_64_syscall_packet_slot_complete(&slot, generation, NUS_X86_64_SYSCALL_C_ADAPTER_OK) == NUS_X86_64_SYSCALL_PACKET_SLOT_OK);
    assert(slot.phase == NUS_X86_64_SYSCALL_PACKET_SLOT_COMPLETED && slot.adapter_status == NUS_X86_64_SYSCALL_C_ADAPTER_OK);
    assert(nus_x86_64_syscall_packet_slot_complete(&slot, generation, NUS_X86_64_SYSCALL_C_ADAPTER_OK) == NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE);
    assert(nus_x86_64_syscall_packet_slot_retire(&slot, generation) == NUS_X86_64_SYSCALL_PACKET_SLOT_OK);
    assert(slot.phase == NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE && slot.packet.magic == 0u);
    assert(nus_x86_64_syscall_packet_slot_retire(&slot, generation) == NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE);
    packet.reserved = 1u;
    assert(nus_x86_64_syscall_packet_slot_prepare(&slot, &packet, &generation) == NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT);
    assert(nus_x86_64_syscall_packet_slot_prepare(NULL, &packet, &generation) == NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT);
    /* Phase 837: dispatch preflight failure must preserve caller output and slot. */
    {
        nus_x86_64_syscall_c_adapter_status adapter_status_out =
            NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE;
        const uint64_t generation_before = slot.generation;
        assert(slot.phase == NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE);
        assert(nus_x86_64_syscall_packet_slot_dispatch(
            &slot, &packet, &adapter_status_out) ==
            NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT);
        assert(slot.phase == NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE);
        assert(slot.generation == generation_before);
        assert(adapter_status_out == NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE);
    }
    /* Phase 838: generation exhaustion must not publish partial slot state. */
    {
        uint64_t generation_out = UINT64_C(0x1122334455667788);
        slot.generation = UINT64_MAX;
        packet.reserved = 0u;
        assert(nus_x86_64_syscall_packet_slot_prepare(
            &slot, &packet, &generation_out) ==
            NUS_X86_64_SYSCALL_PACKET_SLOT_GENERATION_EXHAUSTED);
        assert(slot.phase == NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE);
        assert(slot.generation == UINT64_MAX);
        assert(generation_out == UINT64_C(0x1122334455667788));
    }
    return 0;
}
