/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "secondary-cpu-boot.h"

#define FDT_STRUCT_OFFSET 56u
#define FDT_STRINGS_OFFSET 1024u
#define FDT_TOTAL_SIZE 1280u

static const char fdt_strings[] =
    "#address-cells\0#size-cells\0device_type\0reg\0enable-method\0"
    "compatible\0method\0reg-names\0";
static uint8_t fdt_blob[FDT_TOTAL_SIZE];
static uint32_t fdt_pos;

static _Alignas(64) nusantara_arm64_secondary_boot_t secondary_boots[2];
static _Alignas(16) nusantara_arm64_percpu_t secondary_percps[2];
static int exception_router, irq_scheduler, syscall_service;

static void put32(uint8_t *p, uint32_t value)
{
    p[0] = (uint8_t)(value >> 24);
    p[1] = (uint8_t)(value >> 16);
    p[2] = (uint8_t)(value >> 8);
    p[3] = (uint8_t)value;
}

static uint32_t property_name_offset(const char *name)
{
    const char *p = fdt_strings;
    while (p < fdt_strings + sizeof(fdt_strings)) {
        if (strcmp(p, name) == 0)
            return (uint32_t)(p - fdt_strings);
        p += strlen(p) + 1u;
    }
    assert(0);
    return 0u;
}

static void token(uint32_t value)
{
    put32(fdt_blob + fdt_pos, value);
    fdt_pos += 4u;
}

static void begin_node(const char *name)
{
    size_t length = strlen(name) + 1u;
    token(1u);
    memcpy(fdt_blob + fdt_pos, name, length);
    fdt_pos = (fdt_pos + (uint32_t)length + 3u) & ~3u;
}

static void end_node(void)
{
    token(2u);
}

static void property(const char *name, const void *value, uint32_t length)
{
    uint32_t padded = (length + 3u) & ~3u;
    token(3u);
    put32(fdt_blob + fdt_pos, length);
    put32(fdt_blob + fdt_pos + 4u, property_name_offset(name));
    fdt_pos += 8u;
    if (length != 0u)
        memcpy(fdt_blob + fdt_pos, value, length);
    memset(fdt_blob + fdt_pos + length, 0, padded - length);
    fdt_pos += padded;
}

static void property32(const char *name, uint32_t value)
{
    uint8_t bytes[4];
    put32(bytes, value);
    property(name, bytes, sizeof(bytes));
}

static void property64(const char *name, uint64_t value)
{
    uint8_t bytes[8];
    put32(bytes, (uint32_t)(value >> 32));
    put32(bytes + 4u, (uint32_t)value);
    property(name, bytes, sizeof(bytes));
}

static void property_string(const char *name, const char *value)
{
    property(name, value, (uint32_t)strlen(value) + 1u);
}

/*
 * One valid FDT contains the three independent discovery inputs consumed by
 * Phase 208: /cpus, /psci, and a GICv3 node with distributor + redistributor.
 */
static void make_valid_fdt(void)
{
    uint8_t gic_reg[24];
    static const char cpu[] = "cpu";
    static const char psci_method[] = "psci";
    static const char gic_names[] = "GICD\0GICR\0";

    memset(fdt_blob, 0, sizeof(fdt_blob));
    fdt_pos = FDT_STRUCT_OFFSET;

    begin_node("");
    property32("#address-cells", 2u);
    property32("#size-cells", 1u);

    begin_node("cpus");
    property32("#address-cells", 2u);
    begin_node("cpu@0");
    property("device_type", cpu, sizeof(cpu));
    property64("reg", 0u);
    property("enable-method", psci_method, sizeof(psci_method));
    end_node();
    begin_node("cpu@1");
    property("device_type", cpu, sizeof(cpu));
    property64("reg", 1u);
    property("enable-method", psci_method, sizeof(psci_method));
    end_node();
    begin_node("cpu@2");
    property("device_type", cpu, sizeof(cpu));
    property64("reg", 2u);
    property("enable-method", psci_method, sizeof(psci_method));
    end_node();
    end_node();

    begin_node("psci");
    property_string("compatible", "arm,psci-1.0");
    property_string("method", "hvc");
    end_node();

    begin_node("intc");
    property_string("compatible", "arm,gic-v3");
    put32(gic_reg, 0u);
    put32(gic_reg + 4u, UINT32_C(0x08000000));
    put32(gic_reg + 8u, UINT32_C(0x00010000));
    put32(gic_reg + 12u, 0u);
    put32(gic_reg + 16u, UINT32_C(0x080a0000));
    put32(gic_reg + 20u, UINT32_C(0x00020000));
    property("reg", gic_reg, sizeof(gic_reg));
    property("reg-names", gic_names, sizeof(gic_names));
    end_node();

    end_node();
    token(9u);

    put32(fdt_blob, UINT32_C(0xd00dfeed));
    put32(fdt_blob + 4u, FDT_TOTAL_SIZE);
    put32(fdt_blob + 8u, FDT_STRUCT_OFFSET);
    put32(fdt_blob + 12u, FDT_STRINGS_OFFSET);
    put32(fdt_blob + 16u, 40u);
    put32(fdt_blob + 20u, 17u);
    put32(fdt_blob + 24u, 16u);
    put32(fdt_blob + 28u, 0u);
    put32(fdt_blob + 32u, sizeof(fdt_strings));
    put32(fdt_blob + 36u, fdt_pos - FDT_STRUCT_OFFSET);
    memcpy(fdt_blob + FDT_STRINGS_OFFSET, fdt_strings, sizeof(fdt_strings));
}

static int publish_ok(
    void *context, const nusantara_arm64_secondary_boot_t *boot)
{
    (void)context;
    return boot != 0;
}

typedef struct transport_context {
    size_t calls;
} transport_context_t;

static int64_t mock_psci_transport(
    void *context, nusantara_arm64_psci_conduit_t conduit,
    uint32_t function_id, uint64_t target_mpidr,
    uint64_t entry, uint64_t descriptor)
{
    transport_context_t *mock = (transport_context_t *)context;
    ++mock->calls;
    assert(conduit == NUSANTARA_ARM64_PSCI_CONDUIT_HVC);
    assert(function_id == NUSANTARA_ARM64_PSCI_FN_CPU_ON64);
    assert(target_mpidr == 1u || target_mpidr == 2u);
    assert(entry == UINT64_C(0x8000));
    assert(descriptor == (uint64_t)(uintptr_t)&secondary_boots[target_mpidr - 1u]);
    nusantara_arm64_secondary_bootstrap(descriptor);
    return 0;
}

static int64_t unused_psci_transport(
    void *context, nusantara_arm64_psci_conduit_t conduit,
    uint32_t function_id, uint64_t arg0, uint64_t arg1, uint64_t arg2)
{
    (void)context;
    (void)conduit;
    (void)function_id;
    (void)arg0;
    (void)arg1;
    (void)arg2;
    return -1;
}

int main(void)
{
    uint8_t invalid_fdt[40] = {0};
    nusantara_arm64_fdt_cpu_t cpus[4];
    nusantara_arm64_secondary_cpu_candidate_t candidate_scratch[4];
    nusantara_arm64_fdt_gicv3_region_t redist_scratch[2];
    nusantara_arm64_secondary_cpu_resources_t resources[4] = {{0}};
    nusantara_arm64_secondary_cpu_launch_binding_t bindings[4] = {{0}};
    nusantara_arm64_secondary_cpu_start_request_t requests[4];
    nusantara_arm64_secondary_cpu_candidate_t secondary[4];
    nusantara_arm64_fdt_gicv3_region_t redistributors[2];
    nusantara_arm64_secondary_cpu_boot_storage_t storage = {
        cpus, 4u, candidate_scratch, 4u, redist_scratch, 2u,
        resources, bindings, requests, 4u, secondary, 4u,
        redistributors, 2u
    };
    nusantara_arm64_secondary_cpu_boot_result_t result;
    transport_context_t transport = {0u};

    memset(&result, 0xa5, sizeof(result));
    assert(nusantara_arm64_secondary_cpu_boot_from_fdt(
        invalid_fdt, sizeof(invalid_fdt), 0u, &storage,
        unused_psci_transport, 0, 8u, &result) ==
        NUSANTARA_ARM64_SECONDARY_CPU_BOOT_DISCOVERY_FAILED);
    assert(result.discovery_status == NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_FDT);
    assert(result.launch.prepared_count == 0u);
    assert(result.launch.accepted_count == 0u);
    assert(result.launch.online_count == 0u);
    assert(result.launch.failed_index == SIZE_MAX);

    assert(nusantara_arm64_secondary_cpu_boot_from_fdt(
        0, sizeof(invalid_fdt), 0u, &storage,
        0, 0, 8u, &result) ==
        NUSANTARA_ARM64_SECONDARY_CPU_BOOT_INVALID_ARGUMENT);
    assert(result.launch.prepared_count == 0u);
    assert(result.discovery_status == NUSANTARA_ARM64_FDT_BOOT_PLAN_INVALID_ARGUMENT);
    assert(result.launch_status == NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_INVALID_ARGUMENT);
    assert(result.plan.distributor_base == 0u);
    assert(result.plan.distributor_length == 0u);
    assert(result.plan.secondary_cpu_count == 0u);
    assert(result.plan.redistributor_region_count == 0u);
    assert((int)result.plan.psci_conduit == 0);
    assert(result.launch.accepted_count == 0u);
    assert(result.launch.online_count == 0u);
    assert(result.launch.failed_index == SIZE_MAX);

    make_valid_fdt();
    resources[0] = (nusantara_arm64_secondary_cpu_resources_t) {
        .logical_id = 1u,
        .boot = &secondary_boots[0],
        .percpu = &secondary_percps[0],
        .boot_stack_base = (uintptr_t)0x100000u,
        .boot_stack_size = 0x1000u,
        .exception_stack_base = (uintptr_t)0x110000u,
        .exception_stack_size = 0x1000u,
        .exception_router = &exception_router,
        .irq_scheduler = &irq_scheduler,
        .syscall_service = &syscall_service
    };
    resources[1] = (nusantara_arm64_secondary_cpu_resources_t) {
        .logical_id = 2u,
        .boot = &secondary_boots[1],
        .percpu = &secondary_percps[1],
        .boot_stack_base = (uintptr_t)0x102000u,
        .boot_stack_size = 0x1000u,
        .exception_stack_base = (uintptr_t)0x112000u,
        .exception_stack_size = 0x1000u,
        .exception_router = &exception_router,
        .irq_scheduler = &irq_scheduler,
        .syscall_service = &syscall_service
    };
    bindings[0] = (nusantara_arm64_secondary_cpu_launch_binding_t) {
        (uintptr_t)&secondary_boots[0], (uintptr_t)0x8000u, publish_ok, 0
    };
    bindings[1] = (nusantara_arm64_secondary_cpu_launch_binding_t) {
        (uintptr_t)&secondary_boots[1], (uintptr_t)0x8000u, publish_ok, 0
    };

    assert(nusantara_arm64_secondary_cpu_boot_from_fdt(
        fdt_blob, sizeof(fdt_blob), 0u, &storage,
        mock_psci_transport, &transport, 8u, &result) ==
        NUSANTARA_ARM64_SECONDARY_CPU_BOOT_OK);
    assert(result.discovery_status == NUSANTARA_ARM64_FDT_BOOT_PLAN_OK);
    assert(result.launch_status == NUSANTARA_ARM64_SECONDARY_CPU_LAUNCH_OK);
    assert(result.plan.distributor_base == UINT64_C(0x08000000));
    assert(result.plan.distributor_length == UINT64_C(0x10000));
    assert(result.plan.secondary_cpu_count == 2u);
    assert(result.plan.redistributor_region_count == 1u);
    assert(result.plan.psci_conduit == NUSANTARA_ARM64_PSCI_CONDUIT_HVC);
    assert(result.launch.prepared_count == 2u);
    assert(result.launch.accepted_count == 2u);
    assert(result.launch.online_count == 2u);
    assert(result.launch.failed_index == SIZE_MAX);
    assert(transport.calls == 2u);
    assert(nusantara_arm64_secondary_get_state(&secondary_boots[0]) ==
        NUSANTARA_ARM64_SECONDARY_ONLINE);
    assert(nusantara_arm64_secondary_get_state(&secondary_boots[1]) ==
        NUSANTARA_ARM64_SECONDARY_ONLINE);
    assert(nusantara_arm64_percpu_current() == &secondary_percps[1]);
    puts("Phase 208: FDT-to-secondary CPU boot coordinator (2 CPUs): PASS");
    return 0;
}
