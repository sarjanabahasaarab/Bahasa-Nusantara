/* SPDX-License-Identifier: Apache-2.0 */
#include "psci.h"

static int64_t native_transport(
    void *context, nusantara_arm64_psci_conduit_t conduit,
    uint32_t function_id, uint64_t arg0, uint64_t arg1, uint64_t arg2)
{
    (void)context;
#if defined(__aarch64__)
    register uint64_t x0 __asm__("x0") = (uint64_t)function_id;
    register uint64_t x1 __asm__("x1") = arg0;
    register uint64_t x2 __asm__("x2") = arg1;
    register uint64_t x3 __asm__("x3") = arg2;
    if (conduit == NUSANTARA_ARM64_PSCI_CONDUIT_HVC) {
        __asm__ volatile("hvc #0"
                         : "+r"(x0)
                         : "r"(x1), "r"(x2), "r"(x3)
                         : "memory", "cc");
    } else {
        __asm__ volatile("smc #0"
                         : "+r"(x0)
                         : "r"(x1), "r"(x2), "r"(x3)
                         : "memory", "cc");
    }
    return (int64_t)x0;
#else
    (void)conduit;
    (void)function_id;
    (void)arg0;
    (void)arg1;
    (void)arg2;
    return INT64_MIN;
#endif
}

nusantara_arm64_psci_status_t nusantara_arm64_psci_cpu_on_with_transport(
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    nusantara_arm64_psci_conduit_t conduit, uint64_t target_mpidr,
    uintptr_t secondary_entry, uint64_t context_id, int64_t *psci_result)
{
    if (transport == 0 || psci_result == 0 ||
        (conduit != NUSANTARA_ARM64_PSCI_CONDUIT_HVC &&
         conduit != NUSANTARA_ARM64_PSCI_CONDUIT_SMC) ||
        target_mpidr == UINT64_MAX || secondary_entry == 0u ||
        (secondary_entry & 0x3u) != 0u)
        return NUSANTARA_ARM64_PSCI_INVALID_ARGUMENT;

    *psci_result = transport(transport_context, conduit,
                             NUSANTARA_ARM64_PSCI_FN_CPU_ON64,
                             target_mpidr, (uint64_t)secondary_entry,
                             context_id);
    return NUSANTARA_ARM64_PSCI_OK;
}

nusantara_arm64_psci_status_t nusantara_arm64_psci_cpu_on(
    nusantara_arm64_psci_conduit_t conduit, uint64_t target_mpidr,
    uintptr_t secondary_entry, uint64_t context_id, int64_t *psci_result)
{
#if defined(__aarch64__)
    return nusantara_arm64_psci_cpu_on_with_transport(
        native_transport, 0, conduit, target_mpidr, secondary_entry,
        context_id, psci_result);
#else
    (void)conduit;
    (void)target_mpidr;
    (void)secondary_entry;
    (void)context_id;
    (void)psci_result;
    (void)native_transport;
    return NUSANTARA_ARM64_PSCI_UNSUPPORTED_HOST;
#endif
}
