/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-boot.h"
#include <stddef.h>

_Static_assert(offsetof(nusantara_arm64_secondary_boot_t, stack_top) == 24u,
               "secondary trampoline stack_top offset changed");
_Static_assert(offsetof(nusantara_arm64_secondary_boot_t, percpu) == 32u,
               "secondary trampoline percpu offset changed");
_Static_assert(_Alignof(nusantara_arm64_secondary_boot_t) >= 64u,
               "secondary boot descriptor must be cache-line aligned");

static int boot_valid(const nusantara_arm64_secondary_boot_t *boot)
{
    return boot != 0 && (((uintptr_t)boot & 63u) == 0u) &&
           boot->magic == NUSANTARA_ARM64_SECONDARY_BOOT_MAGIC &&
           boot->version == NUSANTARA_ARM64_SECONDARY_BOOT_VERSION &&
           boot->target_mpidr != UINT64_MAX &&
           boot->stack_top != 0u && (boot->stack_top & 15u) == 0u &&
           nusantara_arm64_percpu_validate(boot->percpu) &&
           boot->percpu->logical_id == boot->logical_id &&
           (boot->percpu->flags & NUSANTARA_ARM64_PERCPU_READY) != 0u;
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

    if (!boot_valid(boot))
        return;
    if (!__atomic_compare_exchange_n(&boot->state, &expected,
            NUSANTARA_ARM64_SECONDARY_ENTERED, 0,
            __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE))
        return;

    if (nusantara_arm64_percpu_set_current(boot->percpu) !=
        NUSANTARA_ARM64_PERCPU_OK) {
        __atomic_store_n(&boot->state, NUSANTARA_ARM64_SECONDARY_FAILED,
                         __ATOMIC_RELEASE);
        return;
    }

    __atomic_store_n(&boot->state, NUSANTARA_ARM64_SECONDARY_ONLINE,
                     __ATOMIC_RELEASE);
}
