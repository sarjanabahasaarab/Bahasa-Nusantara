/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_TLB_SHOOTDOWN_H
#define NUSANTARA_X86_64_TLB_SHOOTDOWN_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_TLB_MAX_CPUS 64u
typedef struct nus_x86_64_tlb_shootdown_ops {
    void *context;
    /* Platform must serialize CPU hotplug for this snapshot's lifetime. */
    int (*online_cpu_mask)(void *context, uint64_t *mask);
    int (*current_cpu)(void *context, uint32_t *cpu_id);
    void (*invalidate_local)(void *context, uint64_t virtual_address);
    /* Return 0 only after every target CPU has invalidated; must be bounded. */
    int (*remote_invalidate_and_wait)(void *context, uint64_t target_mask,
        uint64_t virtual_address, uint64_t generation, uint64_t timeout_ticks);
} nus_x86_64_tlb_shootdown_ops;
typedef enum nus_x86_64_tlb_shootdown_status {
    NUS_X86_64_TLB_SHOOTDOWN_OK = 0,
    NUS_X86_64_TLB_SHOOTDOWN_INVALID_ARGUMENT = -1,
    NUS_X86_64_TLB_SHOOTDOWN_BACKEND_FAILURE = -2,
    NUS_X86_64_TLB_SHOOTDOWN_REMOTE_TIMEOUT = -3
} nus_x86_64_tlb_shootdown_status;
/* Synchronous barrier. On any error, caller MUST retain affected page-table
 * frames. generation is monotonic per address space. Caller serializes CPU
 * hotplug and address-space membership while this operation is in progress. */
int nus_x86_64_tlb_shootdown_page(const nus_x86_64_tlb_shootdown_ops *ops,
    uint64_t virtual_address, uint64_t generation, uint64_t timeout_ticks);
#ifdef __cplusplus
}
#endif
#endif
