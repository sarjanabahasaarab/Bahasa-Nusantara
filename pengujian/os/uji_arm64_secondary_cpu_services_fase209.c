/* SPDX-License-Identifier: Apache-2.0 */
#include "secondary-cpu-services.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

typedef struct dispatch_probe {
    uint64_t fail_mpidr;
    size_t calls;
} dispatch_probe_t;

static uint64_t read64_unused(void *context, uintptr_t address)
{
    (void)context;
    (void)address;
    return 0u;
}

static nusantara_gicv3_status_t dispatch_local_gic(
    void *context, uint64_t target_mpidr,
    const nusantara_gicv3_t *primary,
    uintptr_t redist_base, uintptr_t redist_size,
    nusantara_gicv3_read64_fn read64, void *read64_context,
    const nusantara_gicv3_cpu_interface_t *cpu_interface,
    nusantara_gicv3_t *output)
{
    dispatch_probe_t *probe = context;
    (void)redist_base;
    (void)redist_size;
    (void)read64;
    (void)read64_context;
    (void)cpu_interface;
    ++probe->calls;
    if (target_mpidr == probe->fail_mpidr)
        return NUSANTARA_GICV3_INVALID_ARGUMENT;
    output->distributor_base = primary->distributor_base;
    output->redistributor_base = (uintptr_t)(0x080a0000u +
        (target_mpidr & 0xffu) * 0x20000u);
    output->distributor_ready = 1u;
    output->redistributor_ready = 1u;
    output->cpu_interface_ready = 1u;
    return NUSANTARA_GICV3_OK;
}

static void prepare_cpu(nusantara_arm64_secondary_boot_t *boot,
                        nusantara_arm64_percpu_t *percpu,
                        uint32_t logical_id, uint64_t mpidr)
{
    assert(nusantara_arm64_percpu_prepare(percpu, logical_id) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_bind(percpu, (void *)1u, (void *)2u,
        (void *)3u, 0x8000u) == NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_percpu_mark_ready(percpu) ==
        NUSANTARA_ARM64_PERCPU_OK);
    assert(nusantara_arm64_secondary_prepare(boot, logical_id, mpidr,
        0x9000u, percpu) == NUSANTARA_ARM64_SECONDARY_PREPARED);
    nusantara_arm64_secondary_bootstrap((uint64_t)(uintptr_t)boot);
    assert(nusantara_arm64_secondary_get_state(boot) ==
        NUSANTARA_ARM64_SECONDARY_ONLINE);
}

int main(void)
{
    _Alignas(64) static nusantara_arm64_secondary_boot_t boots[2];
    _Alignas(16) static nusantara_arm64_percpu_t percpu[2];
    _Alignas(64) static nusantara_arm64_ipi_mailbox_t mailboxes[2];
    static nusantara_gicv3_t outputs[2];
    static nusantara_gicv3_secondary_batch_item_t gic_items[2];
    nusantara_arm64_secondary_cpu_services_item_t items[2];
    nusantara_arm64_secondary_cpu_services_storage_t storage = {
        gic_items, 2u
    };
    nusantara_gicv3_t primary;
    nusantara_gicv3_cpu_interface_t cpu_interface;
    dispatch_probe_t probe = {UINT64_MAX, 0u};
    size_t initialized = 99u, failed = 99u;

    memset(&primary, 0, sizeof(primary));
    memset(&cpu_interface, 0, sizeof(cpu_interface));
    memset(mailboxes, 0, sizeof(mailboxes));
    primary.distributor_ready = 1u;
    primary.distributor_base = 0x08000000u;
    primary.poll_limit = 100u;
    prepare_cpu(&boots[0], &percpu[0], 1u, 0x101u);
    prepare_cpu(&boots[1], &percpu[1], 2u, 0x102u);
    items[0].boot = &boots[0]; items[0].gic = &outputs[0];
    items[0].mailbox = &mailboxes[0];
    items[1].boot = &boots[1]; items[1].gic = &outputs[1];
    items[1].mailbox = &mailboxes[1];

    assert(nusantara_arm64_secondary_cpu_services_init(
        &primary, 0x080a0000u, 0x00200000u, read64_unused, 0,
        &cpu_interface, dispatch_local_gic, &probe, items, 2u,
        &storage, &initialized, &failed) ==
        NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_OK);
    assert(initialized == 2u && failed == SIZE_MAX);
    assert(probe.calls == 2u);
    assert(outputs[0].cpu_interface_ready == 1u);
    assert(outputs[1].redistributor_ready == 1u);
    assert(mailboxes[0].ready == 1u && mailboxes[1].ready == 1u);
    assert(mailboxes[0].target_mpidr == 0x101u);
    assert(mailboxes[1].logical_id == 2u);

    memset(mailboxes, 0, sizeof(mailboxes));
    memset(outputs, 0, sizeof(outputs));
    probe.calls = 0u;
    probe.fail_mpidr = 0x102u;
    initialized = 99u; failed = 99u;
    assert(nusantara_arm64_secondary_cpu_services_init(
        &primary, 0x080a0000u, 0x00200000u, read64_unused, 0,
        &cpu_interface, dispatch_local_gic, &probe, items, 2u,
        &storage, &initialized, &failed) ==
        NUSANTARA_ARM64_SECONDARY_CPU_SERVICES_GIC_FAILED);
    assert(initialized == 0u && failed == 1u);
    assert(mailboxes[0].ready == 0u && mailboxes[1].ready == 0u);
    return 0;
}
