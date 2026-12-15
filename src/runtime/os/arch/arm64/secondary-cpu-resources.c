/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-cpu-resources.h"

static int range_end(uintptr_t base, size_t size, uintptr_t *end)
{
    if (size == 0u || base > UINTPTR_MAX - (uintptr_t)size)
        return 0;
    *end = base + (uintptr_t)size;
    return 1;
}

static int ranges_overlap(uintptr_t a_base, size_t a_size,
                          uintptr_t b_base, size_t b_size)
{
    uintptr_t a_end, b_end;
    if (!range_end(a_base, a_size, &a_end) ||
        !range_end(b_base, b_size, &b_end))
        return 1;
    return a_base < b_end && b_base < a_end;
}

static int resource_valid(const nusantara_arm64_secondary_cpu_resources_t *r)
{
    uintptr_t boot_end, exception_end;
    if (r->boot == 0 || r->percpu == 0 ||
        (((uintptr_t)r->boot & 63u) != 0u) ||
        (((uintptr_t)r->percpu & 15u) != 0u) ||
        r->boot->magic != 0u || r->percpu->magic != 0u ||
        r->exception_router == 0 || r->irq_scheduler == 0 ||
        r->syscall_service == 0 ||
        (r->boot_stack_base & 15u) != 0u ||
        (r->exception_stack_base & 15u) != 0u ||
        !range_end(r->boot_stack_base, r->boot_stack_size, &boot_end) ||
        !range_end(r->exception_stack_base, r->exception_stack_size,
                   &exception_end) ||
        (boot_end & 15u) != 0u || (exception_end & 15u) != 0u ||
        ranges_overlap(r->boot_stack_base, r->boot_stack_size,
                       r->exception_stack_base, r->exception_stack_size))
        return 0;
    if (ranges_overlap((uintptr_t)r->boot, sizeof(*r->boot),
                       r->boot_stack_base, r->boot_stack_size) ||
        ranges_overlap((uintptr_t)r->boot, sizeof(*r->boot),
                       r->exception_stack_base, r->exception_stack_size) ||
        ranges_overlap((uintptr_t)r->percpu, sizeof(*r->percpu),
                       r->boot_stack_base, r->boot_stack_size) ||
        ranges_overlap((uintptr_t)r->percpu, sizeof(*r->percpu),
                       r->exception_stack_base, r->exception_stack_size) ||
        ranges_overlap((uintptr_t)r->boot, sizeof(*r->boot),
                       (uintptr_t)r->percpu, sizeof(*r->percpu)))
        return 0;
    return 1;
}

static int resource_pair_disjoint(
    const nusantara_arm64_secondary_cpu_resources_t *a,
    const nusantara_arm64_secondary_cpu_resources_t *b)
{
    return a->logical_id != b->logical_id &&
        a->boot != b->boot && a->percpu != b->percpu &&
        !ranges_overlap((uintptr_t)a->boot, sizeof(*a->boot),
                        (uintptr_t)b->boot, sizeof(*b->boot)) &&
        !ranges_overlap((uintptr_t)a->percpu, sizeof(*a->percpu),
                        (uintptr_t)b->percpu, sizeof(*b->percpu)) &&
        !ranges_overlap((uintptr_t)a->boot, sizeof(*a->boot),
                        (uintptr_t)b->percpu, sizeof(*b->percpu)) &&
        !ranges_overlap((uintptr_t)a->percpu, sizeof(*a->percpu),
                        (uintptr_t)b->boot, sizeof(*b->boot)) &&
        !ranges_overlap(a->boot_stack_base, a->boot_stack_size,
                        b->boot_stack_base, b->boot_stack_size) &&
        !ranges_overlap(a->boot_stack_base, a->boot_stack_size,
                        b->exception_stack_base, b->exception_stack_size) &&
        !ranges_overlap(a->exception_stack_base, a->exception_stack_size,
                        b->boot_stack_base, b->boot_stack_size) &&
        !ranges_overlap(a->exception_stack_base, a->exception_stack_size,
                        b->exception_stack_base, b->exception_stack_size) &&
        !ranges_overlap((uintptr_t)a->boot, sizeof(*a->boot),
                        b->boot_stack_base, b->boot_stack_size) &&
        !ranges_overlap((uintptr_t)a->boot, sizeof(*a->boot),
                        b->exception_stack_base, b->exception_stack_size) &&
        !ranges_overlap((uintptr_t)a->percpu, sizeof(*a->percpu),
                        b->boot_stack_base, b->boot_stack_size) &&
        !ranges_overlap((uintptr_t)a->percpu, sizeof(*a->percpu),
                        b->exception_stack_base, b->exception_stack_size) &&
        !ranges_overlap((uintptr_t)b->boot, sizeof(*b->boot),
                        a->boot_stack_base, a->boot_stack_size) &&
        !ranges_overlap((uintptr_t)b->boot, sizeof(*b->boot),
                        a->exception_stack_base, a->exception_stack_size) &&
        !ranges_overlap((uintptr_t)b->percpu, sizeof(*b->percpu),
                        a->boot_stack_base, a->boot_stack_size) &&
        !ranges_overlap((uintptr_t)b->percpu, sizeof(*b->percpu),
                        a->exception_stack_base, a->exception_stack_size);
}

nusantara_arm64_secondary_resources_status_t
nusantara_arm64_secondary_cpu_resources_prepare(
    const nusantara_arm64_secondary_cpu_candidate_t *candidates,
    const nusantara_arm64_secondary_cpu_resources_t *resources,
    size_t count, size_t *prepared_count)
{
    if (prepared_count != 0)
        *prepared_count = 0u;
    if (candidates == 0 || resources == 0 || count == 0u ||
        prepared_count == 0)
        return NUSANTARA_ARM64_SECONDARY_RESOURCES_INVALID_ARGUMENT;

    /* Complete, read-only validation pass: no slot is touched before this. */
    for (size_t i = 0u; i < count; ++i) {
        if (candidates[i].target_mpidr == UINT64_MAX)
            return NUSANTARA_ARM64_SECONDARY_RESOURCES_INVALID_CANDIDATE;
        if (!resource_valid(&resources[i]))
            return NUSANTARA_ARM64_SECONDARY_RESOURCES_INVALID_STORAGE;
        for (size_t j = 0u; j < i; ++j) {
            if (candidates[i].target_mpidr ==
                    candidates[j].target_mpidr ||
                !resource_pair_disjoint(&resources[i], &resources[j]))
                return NUSANTARA_ARM64_SECONDARY_RESOURCES_OVERLAPPING_STORAGE;
        }
    }

    for (size_t i = 0u; i < count; ++i) {
        const nusantara_arm64_secondary_cpu_resources_t *r = &resources[i];
        const uintptr_t boot_stack_top =
            r->boot_stack_base + (uintptr_t)r->boot_stack_size;
        const uintptr_t exception_stack_top =
            r->exception_stack_base + (uintptr_t)r->exception_stack_size;

        if (nusantara_arm64_percpu_prepare(r->percpu, r->logical_id) !=
                NUSANTARA_ARM64_PERCPU_OK ||
            nusantara_arm64_percpu_bind(
                r->percpu, r->exception_router, r->irq_scheduler,
                r->syscall_service, exception_stack_top) !=
                NUSANTARA_ARM64_PERCPU_OK ||
            nusantara_arm64_percpu_mark_ready(r->percpu) !=
                NUSANTARA_ARM64_PERCPU_OK ||
            nusantara_arm64_secondary_prepare(
                r->boot, r->logical_id, candidates[i].target_mpidr,
                boot_stack_top, r->percpu) !=
                NUSANTARA_ARM64_SECONDARY_PREPARED)
            return NUSANTARA_ARM64_SECONDARY_RESOURCES_PREPARE_FAILED;
        *prepared_count = i + 1u;
    }
    return NUSANTARA_ARM64_SECONDARY_RESOURCES_OK;
}
