/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_SYSCALL_PACKET_SLOT_H
#define NUSANTARA_X86_64_SYSCALL_PACKET_SLOT_H
#include <stdint.h>
#include "native-syscall-c-adapter.h"
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_SYSCALL_PACKET_SLOT_MAGIC UINT64_C(0x4e555350534c5431)
typedef enum nus_x86_64_syscall_packet_slot_phase {
    NUS_X86_64_SYSCALL_PACKET_SLOT_IDLE = 0,
    NUS_X86_64_SYSCALL_PACKET_SLOT_IN_FLIGHT,
    NUS_X86_64_SYSCALL_PACKET_SLOT_COMPLETED
} nus_x86_64_syscall_packet_slot_phase;
typedef enum nus_x86_64_syscall_packet_slot_status {
    NUS_X86_64_SYSCALL_PACKET_SLOT_OK = 0,
    NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_ARGUMENT,
    NUS_X86_64_SYSCALL_PACKET_SLOT_INVALID_STATE,
    NUS_X86_64_SYSCALL_PACKET_SLOT_GENERATION_EXHAUSTED,
    NUS_X86_64_SYSCALL_PACKET_SLOT_STALE_GENERATION
} nus_x86_64_syscall_packet_slot_status;
/*
 * One slot belongs to one CPU and must be accessed with preemption/migration
 * disabled and serialized against interrupts/re-entry. This is deliberately
 * not an atomic lock and does not pin pointed-to objects; the owner must keep
 * all packet dependencies alive until retire succeeds.
 */
typedef struct nus_x86_64_syscall_packet_slot {
    uint64_t magic;
    uint64_t generation;
    nus_x86_64_syscall_packet_slot_phase phase;
    nus_x86_64_syscall_c_adapter_status adapter_status;
    nus_x86_64_syscall_c_call_packet_t packet;
} nus_x86_64_syscall_packet_slot_t;
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_init(
    nus_x86_64_syscall_packet_slot_t *slot);
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_prepare(
    nus_x86_64_syscall_packet_slot_t *slot,
    const nus_x86_64_syscall_c_call_packet_t *packet,
    uint64_t *generation_out);
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_complete(
    nus_x86_64_syscall_packet_slot_t *slot, uint64_t generation,
    nus_x86_64_syscall_c_adapter_status adapter_status);
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_retire(
    nus_x86_64_syscall_packet_slot_t *slot, uint64_t generation);
/* Synchronous C dispatch through the slot; caller supplies serialization. */
nus_x86_64_syscall_packet_slot_status nus_x86_64_syscall_packet_slot_dispatch(
    nus_x86_64_syscall_packet_slot_t *slot,
    const nus_x86_64_syscall_c_call_packet_t *packet,
    nus_x86_64_syscall_c_adapter_status *adapter_status_out);
#ifdef __cplusplus
}
#endif
#endif
