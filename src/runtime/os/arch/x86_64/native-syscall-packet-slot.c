/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-packet-slot.h"
#include <stddef.h>
#include <string.h>
static int valid_slot(const nus_x86_64_syscall_packet_slot_t *slot) {
    return slot != NULL && slot->magic == NUS_X86_64_SYSCALL_PACKET_SLOT_MAGIC;
}
static int valid_packet(const nus_x86_64_syscall_c_call_packet_t *packet) {
    return packet != NULL && ((uintptr_t)packet & (uintptr_t)7u) == 0u &&
        packet->magic == NUS_X86_64_SYSCALL_C_PACKET_MAGIC &&
        packet->abi_version == NUS_X86_64_SYSCALL_C_PACKET_ABI_VERSION &&
        packet->packet_size == (uint64_t)sizeof(*packet) && packet->reserved == 0u &&
        packet->abi != NULL && packet->manager != NULL && packet->scheduler != NULL &&
        packet->current_task != NULL && packet->out_result != NULL;
}
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_init(
    nus_x86_64_syscall_packet_slot_t *slot) {
    if (slot == NULL) return NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT;
    memset(slot, 0, sizeof(*slot));
    slot->phase = NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE;
    slot->magic = NUS_X86_64_SYSCALL_PACKET_SLOT_MAGIC;
    return NUS_X86_64_SYSCALL_PACKET_SLOT_OK;
}
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_prepare(
    nus_x86_64_syscall_packet_slot_t *slot,
    const nus_x86_64_syscall_c_call_packet_t *packet, uint64_t *generation_out) {
    if (!valid_slot(slot) || !valid_packet(packet) || generation_out == NULL)
        return NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT;
    if (slot->phase != NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE)
        return NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE;
    if (slot->generation == UINT64_MAX)
        return NUS_X86_64_SYSCALL_PACKET_SLOT_GENERATION_EXHAUSTED;
    ++slot->generation;
    memcpy(&slot->packet, packet, sizeof(slot->packet));
    slot->adapter_status = NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT;
    slot->phase = NUS_X86_64_SYSCALL_PACKET_SLOT_IN_FLIGHT;
    *generation_out = slot->generation;
    return NUS_X86_64_SYSCALL_PACKET_SLOT_OK;
}
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_complete(
    nus_x86_64_syscall_packet_slot_t *slot, uint64_t generation,
    nus_x86_64_syscall_c_adapter_status adapter_status) {
    if (!valid_slot(slot)) return NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT;
    if (generation != slot->generation)
        return NUS_X86_64_SYSCALL_PACKET_SLOT_STALE_GENERATION;
    if (slot->phase != NUS_X86_64_SYSCALL_PACKET_SLOT_IN_FLIGHT ||
        adapter_status < NUS_X86_64_SYSCALL_C_ADAPTER_OK ||
        adapter_status > NUS_X86_64_SYSCALL_C_ADAPTER_BRIDGE_FAILURE)
        return NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE;
    slot->adapter_status = adapter_status;
    slot->phase = NUS_X86_64_SYSCALL_PACKET_SLOT_COMPLETED;
    return NUS_X86_64_SYSCALL_PACKET_SLOT_OK;
}
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_retire(
    nus_x86_64_syscall_packet_slot_t *slot, uint64_t generation) {
    if (!valid_slot(slot)) return NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT;
    if (generation != slot->generation)
        return NUS_X86_64_SYSCALL_PACKET_SLOT_STALE_GENERATION;
    if (slot->phase != NUS_X86_64_SYSCALL_PACKET_SLOT_COMPLETED)
        return NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE;
    memset(&slot->packet, 0, sizeof(slot->packet));
    slot->adapter_status = NUS_X86_64_SYSCALL_C_ADAPTER_INVALID_ARGUMENT;
    slot->phase = NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE;
    return NUS_X86_64_SYSCALL_PACKET_SLOT_OK;
}

nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_dispatch(
    nus_x86_64_syscall_packet_slot_t *slot,
    const nus_x86_64_syscall_c_call_packet_t *packet,
    nus_x86_64_syscall_c_adapter_status *adapter_status_out) {
    uint64_t generation = 0u;
    nus_x86_64_syscall_c_adapter_status adapter_status;
    nus_x86_64_syscall_packet_slot_status status;
    if (adapter_status_out == NULL)
        return NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT;
    status = nus_x86_64_syscall_packet_slot_prepare(slot, packet, &generation);
    if (status != NUS_X86_64_SYSCALL_PACKET_SLOT_OK) return status;
    adapter_status = nus_x86_64_syscall_c_adapter_dispatch(&slot->packet);
    status = nus_x86_64_syscall_packet_slot_complete(slot, generation, adapter_status);
    if (status != NUS_X86_64_SYSCALL_PACKET_SLOT_OK) return status;
    *adapter_status_out = adapter_status;
    return nus_x86_64_syscall_packet_slot_retire(slot, generation);
}
