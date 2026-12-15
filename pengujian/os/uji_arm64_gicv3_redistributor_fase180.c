/* SPDX-License-Identifier: Apache-2.0
 * Phase 180 — bounded GICv3 redistributor discovery tests.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "gicv3.h"

#define REGION_BASE ((uintptr_t)0x30000000u)
#define FRAME_128K ((uintptr_t)NUSANTARA_GICR_FRAME_BYTES)
#define FRAME_256K ((uintptr_t)NUSANTARA_GICR_FRAME_BYTES_VLPIS)

typedef struct typer_mock {
    uintptr_t base;
    uint64_t values[4];
    uint32_t reads;
} typer_mock_t;

static uint64_t read_typer(void *context, uintptr_t address) {
    typer_mock_t *mock = context;
    const uintptr_t offset = address - mock->base - NUSANTARA_GICR_TYPER;
    mock->reads++;
    if (offset == 0u) return mock->values[0];
    if (offset == FRAME_128K) return mock->values[1];
    if (offset == FRAME_256K) return mock->values[2];
    if (offset == FRAME_256K + FRAME_128K) return mock->values[3];
    return 0u;
}

static uint64_t typer_for_mpidr(uint64_t mpidr, uint64_t flags) {
    const uint32_t affinity = (uint32_t)((((mpidr >> 32u) & 0xffu) << 24u) |
        (((mpidr >> 16u) & 0xffu) << 16u) |
        (((mpidr >> 8u) & 0xffu) << 8u) | (mpidr & 0xffu));
    return ((uint64_t)affinity << 32u) | flags;
}

int main(void) {
    const uint64_t target = UINT64_C(0x0000000100020304);
    uintptr_t found = 0u;
    typer_mock_t mock = {0};
    mock.base = REGION_BASE;
    mock.values[0] = typer_for_mpidr(0u, NUSANTARA_GICR_TYPER_VLPIS);
    mock.values[2] = typer_for_mpidr(target, NUSANTARA_GICR_TYPER_LAST);

    assert(nusantara_gicv3_find_redistributor(REGION_BASE,
        FRAME_256K + FRAME_128K, target, read_typer, &mock, &found) == NUSANTARA_GICV3_OK);
    assert(found == REGION_BASE + FRAME_256K);
    assert(mock.reads == 2u);

    mock.reads = 0u;
    mock.values[0] = typer_for_mpidr(0u, 0u);
    mock.values[1] = typer_for_mpidr(0u, NUSANTARA_GICR_TYPER_LAST);
    found = 0xdeadbeefu;
    assert(nusantara_gicv3_find_redistributor(REGION_BASE,
        FRAME_128K * 2u, target, read_typer, &mock, &found) ==
        NUSANTARA_GICV3_REDISTRIBUTOR_NOT_FOUND);
    assert(found == 0u && mock.reads == 2u);

    mock.reads = 0u;
    mock.values[0] = typer_for_mpidr(0u, 0u);
    found = 0xdeadbeefu;
    assert(nusantara_gicv3_find_redistributor(REGION_BASE,
        FRAME_128K, target, read_typer, &mock, &found) ==
        NUSANTARA_GICV3_REDISTRIBUTOR_REGION_TRUNCATED);
    assert(found == 0u && mock.reads == 1u);

    assert(nusantara_gicv3_find_redistributor(REGION_BASE,
        FRAME_128K, target, 0, &mock, &found) == NUSANTARA_GICV3_INVALID_ARGUMENT);
    assert(nusantara_gicv3_find_redistributor(REGION_BASE,
        FRAME_128K, UINT64_C(1) << 40u, read_typer, &mock, &found) ==
        NUSANTARA_GICV3_INVALID_ARGUMENT);
    assert(nusantara_gicv3_find_redistributor(
        UINTPTR_MAX & ~(uintptr_t)0xffffu, FRAME_128K, target,
        read_typer, &mock, &found) == NUSANTARA_GICV3_INVALID_ARGUMENT);

    puts("Phase 180: bounded GICv3 redistributor discovery tests passed.");
    return 0;
}
