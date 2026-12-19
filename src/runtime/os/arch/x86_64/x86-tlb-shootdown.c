/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-tlb-shootdown.h"
static int canonical_48(uint64_t address)
{
    uint64_t upper = address >> 48;
    uint64_t sign = (address >> 47) & 1u;
    return sign != 0u ? upper == UINT64_C(0xFFFF) : upper == 0u;
}
int nus_x86_64_tlb_shootdown_page(const nus_x86_64_tlb_shootdown_ops *ops,
    uint64_t virtual_address, uint64_t generation, uint64_t timeout_ticks)
{
    uint64_t online_mask = 0u, local_bit, remote_mask;
    uint32_t cpu_id = 0u;
    if (ops == 0 || ops->online_cpu_mask == 0 || ops->current_cpu == 0 ||
        ops->invalidate_local == 0 || ops->remote_invalidate_and_wait == 0 ||
        generation == 0u || timeout_ticks == 0u ||
        (virtual_address & UINT64_C(0xFFF)) != 0u ||
        !canonical_48(virtual_address))
        return NUS_X86_64_TLB_SHOOTDOWN_INVALID_ARGUMENT;
    if (ops->online_cpu_mask(ops->context, &online_mask) != 0 ||
        ops->current_cpu(ops->context, &cpu_id) != 0 ||
        cpu_id >= NUS_X86_64_TLB_MAX_CPUS)
        return NUS_X86_64_TLB_SHOOTDOWN_BACKEND_FAILURE;
    local_bit = UINT64_C(1) << cpu_id;
    if ((online_mask & local_bit) == 0u)
        return NUS_X86_64_TLB_SHOOTDOWN_BACKEND_FAILURE;
    remote_mask = online_mask & ~local_bit;
    ops->invalidate_local(ops->context, virtual_address);
    if (remote_mask != 0u &&
        ops->remote_invalidate_and_wait(ops->context, remote_mask,
            virtual_address, generation, timeout_ticks) != 0)
        return NUS_X86_64_TLB_SHOOTDOWN_REMOTE_TIMEOUT;
    return NUS_X86_64_TLB_SHOOTDOWN_OK;
}
