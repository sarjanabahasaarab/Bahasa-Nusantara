/* SPDX-License-Identifier: Apache-2.0 */
/* Phase 144: kernel address-space creation contract. */
#include <assert.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "address-space.h"

#define FRAME_COUNT 8u
static alignas(4096) uint8_t pool[FRAME_COUNT][NUSANTARA_ARM64_PAGE_SIZE];
static uint8_t used[FRAME_COUNT];
static uint64_t installed_root;

static int alloc_page(void *ctx, uint64_t *physical, uint64_t **alias)
{
    size_t i;
    (void)ctx;
    if (!physical || !alias) return 0;
    for (i = 0; i < FRAME_COUNT; ++i) if (!used[i]) {
        used[i] = 1u;
        memset(pool[i], 0, sizeof(pool[i]));
        *physical = UINT64_C(0x200000) + (uint64_t)i * NUSANTARA_ARM64_PAGE_SIZE;
        *alias = (uint64_t *)(void *)pool[i];
        return 1;
    }
    return 0;
}
static int resolve_page(void *ctx, uint64_t physical, uint64_t **alias)
{
    size_t i;
    (void)ctx;
    if (!alias || physical < UINT64_C(0x200000) ||
        ((physical - UINT64_C(0x200000)) & (NUSANTARA_ARM64_PAGE_SIZE - 1u))) return 0;
    i = (size_t)((physical - UINT64_C(0x200000)) / NUSANTARA_ARM64_PAGE_SIZE);
    if (i >= FRAME_COUNT || !used[i]) return 0;
    *alias = (uint64_t *)(void *)pool[i];
    return 1;
}
static void release_page(void *ctx, uint64_t physical)
{
    size_t i;
    (void)ctx;
    assert(physical >= UINT64_C(0x200000));
    i = (size_t)((physical - UINT64_C(0x200000)) / NUSANTARA_ARM64_PAGE_SIZE);
    assert(i < FRAME_COUNT && used[i]);
    used[i] = 0u;
}
static int install_root(void *ctx, uint64_t physical)
{
    (void)ctx;
    if (!physical || (physical & (NUSANTARA_ARM64_PAGE_SIZE - 1u))) return 0;
    installed_root = physical;
    return 1;
}
int main(void)
{
    const nusantara_arm64_address_space_ops_t ops = {
        alloc_page, resolve_page, release_page, install_root
    };
    nusantara_arm64_address_space_manager_t manager;
    nusantara_arm64_address_space_t kernel = {0}, process = {0}, duplicate = {0};
    memset(used, 0, sizeof(used));
    assert(nusantara_arm64_address_space_manager_init(&manager, &ops, NULL));

    assert(nusantara_arm64_address_space_create_kernel(&manager, &kernel, 1u) ==
           NUSANTARA_ARM64_AS_OK);
    assert(kernel.initialized && kernel.kernel_space);
    assert(nusantara_arm64_address_space_create_kernel(&manager, &duplicate, 2u) ==
           NUSANTARA_ARM64_AS_INVALID_ARGUMENT);
    assert(!duplicate.initialized && manager.count == 1u);

    assert(nusantara_arm64_address_space_create(&manager, &process, 2u) ==
           NUSANTARA_ARM64_AS_OK);
    assert(!process.kernel_space);
    assert(nusantara_arm64_address_space_set_kernel_root(&manager, process.root_physical) ==
           NUSANTARA_ARM64_AS_INVALID_ARGUMENT);
    assert(nusantara_arm64_address_space_set_kernel_root(&manager, UINT64_C(0x900000)) ==
           NUSANTARA_ARM64_AS_INVALID_ARGUMENT);
    assert(nusantara_arm64_address_space_set_kernel_root(&manager, kernel.root_physical) ==
           NUSANTARA_ARM64_AS_OK);
    assert(manager.kernel_root_physical == kernel.root_physical);

    assert(nusantara_arm64_address_space_destroy(&manager, &kernel) ==
           NUSANTARA_ARM64_AS_INVALID_ARGUMENT);
    assert(nusantara_arm64_address_space_switch(&manager, &kernel) ==
           NUSANTARA_ARM64_AS_OK);
    assert(installed_root == kernel.root_physical);
    assert(nusantara_arm64_address_space_destroy(&manager, &process) ==
           NUSANTARA_ARM64_AS_OK);
    assert(nusantara_arm64_address_space_destroy(&manager, &kernel) ==
           NUSANTARA_ARM64_AS_INVALID_ARGUMENT);
    puts("Phase 144: unique kernel object, provenance checks, protected lifetime: PASS");
    return 0;
}
