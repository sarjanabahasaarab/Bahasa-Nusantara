/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_RING3_LAUNCH_PREFLIGHT_H
#define NUSANTARA_X86_64_RING3_LAUNCH_PREFLIGHT_H
#include <stdint.h>
#include "native-user-entry.h"
#include "kernel-stack-pmm.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_launch_status {
 NUS_X86_64_LAUNCH_OK=0,
 NUS_X86_64_LAUNCH_INVALID_ARGUMENT=-1,
 NUS_X86_64_LAUNCH_IMAGE_MISMATCH=-2,
 NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY=-3,
 NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID=-4,
 NUS_X86_64_LAUNCH_TSS_INVALID=-5
} nus_x86_64_launch_status;
typedef struct nus_x86_64_ring3_launch_packet {
 uint64_t pml4_physical;
 uint64_t kernel_stack_top;
 nus_x86_64_user_iret_frame user_frame;
 uint8_t validated;
} nus_x86_64_ring3_launch_packet;
/* Preflight only: does not change CR3, TSS, scheduler state, or execute IRETQ.
 * Caller must serialize the objects and keep all backing storage pinned. */
nus_x86_64_launch_status nus_x86_64_ring3_launch_preflight(
 const nus_x86_64_native_process_image *,
 const nus_x86_64_user_entry_context *,
 const nus_x86_64_kernel_stack_pmm_t *,
 const nus_x86_64_native_gdt_tss *,
 nus_x86_64_ring3_launch_packet *);
#ifdef __cplusplus
}
#endif
#endif
