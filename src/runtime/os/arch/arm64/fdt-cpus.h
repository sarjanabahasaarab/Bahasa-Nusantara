/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_CPUS_H
#define NUSANTARA_ARM64_FDT_CPUS_H
#include <stddef.h>
#include <stdint.h>

typedef struct nusantara_arm64_fdt_cpu {
    uint64_t mpidr;
    uint8_t enabled;
    uint8_t psci;
} nusantara_arm64_fdt_cpu_t;

/* Enumerate direct CPU children of /cpus into caller-owned bounded storage.
 * No allocation, CPU_ON, or hardware state changes occur. CPU nodes with
 * device_type="cpu" are returned even when disabled or not PSCI-enabled.
 * Returns 1 on a complete valid parse, 0 on malformed input/capacity error.
 */
int nusantara_arm64_fdt_enumerate_cpus(
    const void *blob, size_t available_bytes,
    nusantara_arm64_fdt_cpu_t *cpus, size_t capacity, size_t *count);

#endif
