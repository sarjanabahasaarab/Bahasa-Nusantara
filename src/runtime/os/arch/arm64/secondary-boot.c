/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-boot.h"
#include <stddef.h>

#if defined(NUSANTARA_ARM64_SMP_ENTRY_DIAGNOSTIC)
extern void nusantara_phase524_secondary_entry_reached(void);
extern void nusantara_phase669_secondary_pmm_test(void);
#endif

_Static_assert(offsetof(nusantara_arm64_secondary_boot_t, stack_top) == 24u,
               "secondary trampoline stack_top offset changed");
_Static_assert(offsetof(nusantara_arm64_secondary_boot_t, percpu) == 32u,
               "secondary trampoline percpu offset changed");
_Static_assert(_Alignof(nusantara_arm64_secondary_boot_t) >= 64u,
               "secondary boot descriptor must be cache-line aligned");

static int boot_header_valid(const nusantara_arm64_secondary_boot_t *boot)
{
    return boot != 0 && (((uintptr_t)boot & 63u) == 0u) &&
           boot->magic == NUSANTARA_ARM64_SECONDARY_BOOT_MAGIC &&
           boot->version == NUSANTARA_ARM64_SECONDARY_BOOT_VERSION &&
           boot->target_mpidr != UINT64_MAX;
}

static int boot_payload_valid(const nusantara_arm64_secondary_boot_t *boot)
{
    return boot != 0 && boot->stack_top != 0u &&
           (boot->stack_top & 15u) == 0u &&
           nusantara_arm64_percpu_validate(boot->percpu) &&
           boot->percpu->logical_id == boot->logical_id &&
           (boot->percpu->flags & NUSANTARA_ARM64_PERCPU_READY) != 0u;
}

static int boot_valid(const nusantara_arm64_secondary_boot_t *boot)
{
    return boot_header_valid(boot) && boot_payload_valid(boot);
}

nusantara_arm64_secondary_state_t nusantara_arm64_secondary_prepare(
    nusantara_arm64_secondary_boot_t *boot, uint32_t logical_id,
    uint64_t target_mpidr, uintptr_t stack_top,
    nusantara_arm64_percpu_t *percpu)
{
    if (boot == 0 || (((uintptr_t)boot & 63u) != 0u) ||
        target_mpidr == UINT64_MAX || stack_top == 0u ||
        (stack_top & 15u) != 0u || !nusantara_arm64_percpu_validate(percpu) ||
        percpu->logical_id != logical_id ||
        (percpu->flags & NUSANTARA_ARM64_PERCPU_READY) == 0u)
        return NUSANTARA_ARM64_SECONDARY_FAILED;

    boot->magic = NUSANTARA_ARM64_SECONDARY_BOOT_MAGIC;
    boot->version = NUSANTARA_ARM64_SECONDARY_BOOT_VERSION;
    boot->logical_id = logical_id;
    boot->target_mpidr = target_mpidr;
    boot->stack_top = stack_top;
    boot->percpu = percpu;
    boot->reserved = 0u;
    __atomic_store_n(&boot->state, NUSANTARA_ARM64_SECONDARY_PREPARED,
                     __ATOMIC_RELEASE);
    return NUSANTARA_ARM64_SECONDARY_PREPARED;
}

nusantara_arm64_secondary_state_t nusantara_arm64_secondary_get_state(
    const nusantara_arm64_secondary_boot_t *boot)
{
    if (boot == 0 || (((uintptr_t)boot & 63u) != 0u) ||
        boot->magic != NUSANTARA_ARM64_SECONDARY_BOOT_MAGIC ||
        boot->version != NUSANTARA_ARM64_SECONDARY_BOOT_VERSION)
        return NUSANTARA_ARM64_SECONDARY_FAILED;
    return (nusantara_arm64_secondary_state_t)
        __atomic_load_n(&boot->state, __ATOMIC_ACQUIRE);
}

void nusantara_arm64_secondary_bootstrap(uint64_t context_id)
{
    nusantara_arm64_secondary_boot_t *boot =
        (nusantara_arm64_secondary_boot_t *)(uintptr_t)context_id;
    uint32_t expected = NUSANTARA_ARM64_SECONDARY_PREPARED;

    /*
     * The primary publishes PREPARED with release semantics. Once the header
     * is trusted, report a damaged payload as FAILED instead of leaving the
     * descriptor PREPARED until the primary's bounded wait expires.
     */
    if (!boot_header_valid(boot))
        return;
    if (__atomic_load_n(&boot->state, __ATOMIC_ACQUIRE) !=
            NUSANTARA_ARM64_SECONDARY_PREPARED)
        return;
    if (!boot_payload_valid(boot)) {
        (void)__atomic_compare_exchange_n(&boot->state, &expected,
            NUSANTARA_ARM64_SECONDARY_FAILED, 0,
            __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
        return;
    }
    if (!__atomic_compare_exchange_n(&boot->state, &expected,
            NUSANTARA_ARM64_SECONDARY_ENTERED, 0,
            __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        return;

#if defined(NUSANTARA_ARM64_SMP_ENTRY_DIAGNOSTIC)
    /* The C trampoline callback serializes this marker with primary UART output. */
    nusantara_phase524_secondary_entry_reached();
#endif

    if (nusantara_arm64_percpu_set_current(boot->percpu) !=
        NUSANTARA_ARM64_PERCPU_OK) {
        __atomic_store_n(&boot->state, NUSANTARA_ARM64_SECONDARY_FAILED,
                         __ATOMIC_RELEASE);
        return;
    }

    __atomic_store_n(&boot->state, NUSANTARA_ARM64_SECONDARY_ONLINE,
                     __ATOMIC_RELEASE);
#if defined(NUSANTARA_ARM64_SMP_PMM_DIAGNOSTIC)
    nusantara_phase669_secondary_pmm_test();
#endif
}


nusantara_arm64_secondary_wait_status_t
nusantara_arm64_secondary_wait_online(
    const nusantara_arm64_secondary_boot_t *boot, uint32_t poll_limit)
{
    if (boot == 0 || poll_limit == 0u)
        return NUSANTARA_ARM64_SECONDARY_WAIT_INVALID_ARGUMENT;

    for (uint32_t poll = 0u; poll < poll_limit; ++poll) {
        const nusantara_arm64_secondary_state_t state =
            nusantara_arm64_secondary_get_state(boot);
        if (state == NUSANTARA_ARM64_SECONDARY_ONLINE)
            return NUSANTARA_ARM64_SECONDARY_WAIT_ONLINE;
        if (state == NUSANTARA_ARM64_SECONDARY_FAILED ||
            (state != NUSANTARA_ARM64_SECONDARY_PREPARED &&
             state != NUSANTARA_ARM64_SECONDARY_ENTERED))
            return NUSANTARA_ARM64_SECONDARY_WAIT_FAILED;
    }
    return NUSANTARA_ARM64_SECONDARY_WAIT_TIMEOUT;
}


nusantara_arm64_secondary_start_status_t
nusantara_arm64_secondary_start_with_transport(
    nusantara_arm64_secondary_boot_t *boot,
    uintptr_t descriptor_phys, uintptr_t entry_phys,
    nusantara_arm64_psci_conduit_t conduit,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    nusantara_arm64_secondary_publish_fn publish, void *publish_context,
    int64_t *psci_result)
{
    if (boot == 0 || descriptor_phys == 0u || entry_phys == 0u ||
        (descriptor_phys & 63u) != 0u || (entry_phys & 3u) != 0u ||
        transport == 0 || publish == 0 || psci_result == 0)
        return NUSANTARA_ARM64_SECONDARY_START_INVALID_ARGUMENT;
    if (!boot_valid(boot) ||
        nusantara_arm64_secondary_get_state(boot) !=
            NUSANTARA_ARM64_SECONDARY_PREPARED)
        return NUSANTARA_ARM64_SECONDARY_START_NOT_PREPARED;

    /* Firmware must not observe a partially initialized handoff descriptor. */
    if (publish(publish_context, boot) == 0)
        return NUSANTARA_ARM64_SECONDARY_START_PUBLISH_FAILED;

    if (nusantara_arm64_psci_cpu_on_with_transport(
            transport, transport_context, conduit, boot->target_mpidr,
            entry_phys, (uint64_t)descriptor_phys, psci_result) !=
            NUSANTARA_ARM64_PSCI_OK)
        return NUSANTARA_ARM64_SECONDARY_START_PSCI_TRANSPORT_FAILED;

    /* A zero PSCI result means request accepted, not that the PE is ONLINE. */
    return NUSANTARA_ARM64_SECONDARY_START_OK;
}

nusantara_arm64_secondary_start_wait_status_t
nusantara_arm64_secondary_start_and_wait_with_transport(
    nusantara_arm64_secondary_boot_t *boot,
    uintptr_t descriptor_phys, uintptr_t entry_phys,
    nusantara_arm64_psci_conduit_t conduit,
    nusantara_arm64_psci_transport_fn transport, void *transport_context,
    nusantara_arm64_secondary_publish_fn publish, void *publish_context,
    int64_t *psci_result, uint32_t poll_limit)
{
    nusantara_arm64_secondary_start_status_t start_status;
    nusantara_arm64_secondary_wait_status_t wait_status;

    if (poll_limit == 0u || psci_result == 0)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_INVALID_ARGUMENT;

    start_status = nusantara_arm64_secondary_start_with_transport(
        boot, descriptor_phys, entry_phys, conduit, transport,
        transport_context, publish, publish_context, psci_result);
    if (start_status == NUSANTARA_ARM64_SECONDARY_START_INVALID_ARGUMENT)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_INVALID_ARGUMENT;
    if (start_status == NUSANTARA_ARM64_SECONDARY_START_NOT_PREPARED)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_NOT_PREPARED;
    if (start_status == NUSANTARA_ARM64_SECONDARY_START_PUBLISH_FAILED)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_PUBLISH_FAILED;
    if (start_status == NUSANTARA_ARM64_SECONDARY_START_PSCI_TRANSPORT_FAILED)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_TRANSPORT_FAILED;

    /* PSCI error values (including ALREADY_ON) are policy inputs, not success. */
    if (*psci_result != 0)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_FIRMWARE_REJECTED;

    wait_status = nusantara_arm64_secondary_wait_online(boot, poll_limit);
    if (wait_status == NUSANTARA_ARM64_SECONDARY_WAIT_ONLINE)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_ONLINE;
    if (wait_status == NUSANTARA_ARM64_SECONDARY_WAIT_TIMEOUT)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_TIMEOUT;
    if (wait_status == NUSANTARA_ARM64_SECONDARY_WAIT_INVALID_ARGUMENT)
        return NUSANTARA_ARM64_SECONDARY_START_WAIT_INVALID_ARGUMENT;
    return NUSANTARA_ARM64_SECONDARY_START_WAIT_BOOTSTRAP_FAILED;
}


nusantara_arm64_secondary_start_status_t
nusantara_arm64_secondary_start(
    nusantara_arm64_secondary_boot_t *boot,
    uintptr_t descriptor_phys, uintptr_t entry_phys,
    nusantara_arm64_psci_conduit_t conduit,
    nusantara_arm64_secondary_publish_fn publish, void *publish_context,
    int64_t *psci_result)
{
#if defined(__aarch64__)
    if (boot == 0 || descriptor_phys == 0u || entry_phys == 0u ||
        (descriptor_phys & 63u) != 0u || (entry_phys & 3u) != 0u ||
        publish == 0 || psci_result == 0)
        return NUSANTARA_ARM64_SECONDARY_START_INVALID_ARGUMENT;
    if (!boot_valid(boot) ||
        nusantara_arm64_secondary_get_state(boot) !=
            NUSANTARA_ARM64_SECONDARY_PREPARED)
        return NUSANTARA_ARM64_SECONDARY_START_NOT_PREPARED;
    if (publish(publish_context, boot) == 0)
        return NUSANTARA_ARM64_SECONDARY_START_PUBLISH_FAILED;
    if (nusantara_arm64_psci_cpu_on(conduit, boot->target_mpidr, entry_phys,
            (uint64_t)descriptor_phys, psci_result) != NUSANTARA_ARM64_PSCI_OK)
        return NUSANTARA_ARM64_SECONDARY_START_PSCI_TRANSPORT_FAILED;
    return NUSANTARA_ARM64_SECONDARY_START_OK;
#else
    (void)boot; (void)descriptor_phys; (void)entry_phys; (void)conduit;
    (void)publish; (void)publish_context; (void)psci_result;
    return NUSANTARA_ARM64_SECONDARY_START_PSCI_TRANSPORT_FAILED;
#endif
}
