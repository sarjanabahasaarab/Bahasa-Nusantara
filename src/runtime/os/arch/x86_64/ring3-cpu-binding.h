/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_RING3_CPU_BINDING_H
#define NUSANTARA_X86_64_RING3_CPU_BINDING_H
#include <stdint.h>
#include "ring3-launch-preflight.h"
#include "native-syscall-cpu-local.h"
#include "native-syscall-gs-cpu-local-abi.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_ring3_cpu_binding_status {
 NUS_X86_64_RING3_CPU_BINDING_OK=0,
 NUS_X86_64_RING3_CPU_BINDING_INVALID_ARGUMENT=-1,
 NUS_X86_64_RING3_CPU_BINDING_PACKET_INVALID=-2,
 NUS_X86_64_RING3_CPU_BINDING_CPU_MISMATCH=-3,
 NUS_X86_64_RING3_CPU_BINDING_BUSY=-4,
 NUS_X86_64_RING3_CPU_BINDING_GS_INVALID=-5,
 NUS_X86_64_RING3_CPU_BINDING_STACK_MISMATCH=-6
} nus_x86_64_ring3_cpu_binding_status;
typedef struct nus_x86_64_ring3_cpu_handoff_plan {
 uint64_t cpu_id;
 uint64_t pml4_physical;
 uint64_t kernel_stack_top;
 nus_x86_64_user_iret_frame user_frame;
 uint8_t prepared;
} nus_x86_64_ring3_cpu_handoff_plan;
/*
 * Bind a validated process launch packet to one already initialized CPU-local
 * syscall/GS ABI instance. Caller must run on expected_cpu_id with migration
 * and preemption disabled and serialize CPU-local state. This is a read-only
 * preparation step: it does not publish GS_BASE, change CR3/TSS, reserve a
 * scheduler task, modify interrupt state, or execute IRETQ.
 */
nus_x86_64_ring3_cpu_binding_status nus_x86_64_ring3_cpu_binding_prepare(
 const nus_x86_64_ring3_launch_packet *,
 const nus_x86_64_syscall_cpu_local_t *,
 const nus_x86_64_gs_cpu_local_abi_t *,
 uint64_t expected_cpu_id,
 nus_x86_64_ring3_cpu_handoff_plan *);
#ifdef __cplusplus
}
#endif
#endif
