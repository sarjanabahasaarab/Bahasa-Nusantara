/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "address-space.h"

#define FRAMES 8u
static alignas(4096) uint8_t pool[FRAMES][NUSANTARA_ARM64_PAGE_SIZE];
static uint8_t used[FRAMES];
static uint64_t installed_root;
static unsigned allocations, releases;

static int allocate_page(void *context, uint64_t *physical, uint64_t **alias)
{
    size_t i;
    (void)context;
    if (physical == 0 || alias == 0) return 0;
    for (i = 0u; i < FRAMES; ++i) {
        if (used[i] == 0u) {
            used[i] = 1u;
            memset(pool[i], 0, sizeof(pool[i]));
            *physical = UINT64_C(0x200000) +
                        (uint64_t)i * NUSANTARA_ARM64_PAGE_SIZE;
            *alias = (uint64_t *)(void *)pool[i];
            ++allocations;
            return 1;
        }
    }
    return 0;
}
static int resolve_page(void *context, uint64_t physical, uint64_t **alias)
{
    size_t i;
    (void)context;
    if (alias == 0 || physical < UINT64_C(0x200000) ||
        ((physical - UINT64_C(0x200000)) &
         (NUSANTARA_ARM64_PAGE_SIZE - 1u)) != 0u) return 0;
    i = (size_t)((physical - UINT64_C(0x200000)) /
                 NUSANTARA_ARM64_PAGE_SIZE);
    if (i >= FRAMES || used[i] == 0u) return 0;
    *alias = (uint64_t *)(void *)pool[i];
    return 1;
}
static void release_page(void *context, uint64_t physical)
{
    size_t i;
    (void)context;
    assert(physical >= UINT64_C(0x200000));
    assert(((physical - UINT64_C(0x200000)) &
            (NUSANTARA_ARM64_PAGE_SIZE - 1u)) == 0u);
    i = (size_t)((physical - UINT64_C(0x200000)) /
                 NUSANTARA_ARM64_PAGE_SIZE);
    assert(i < FRAMES && used[i] != 0u);
    used[i] = 0u;
    ++releases;
}
static int install_root(void *context, uint64_t root)
{
    (void)context;
    if (root == 0u ||
        (root & (NUSANTARA_ARM64_PAGE_SIZE - 1u)) != 0u) return 0;
    installed_root = root;
    return 1;
}
int main(void)
{
    const nusantara_arm64_address_space_ops_t ops = {
        allocate_page, resolve_page, release_page, install_root
    };
    nusantara_arm64_address_space_manager_t manager;
    nusantara_arm64_address_space_t first = {0}, second = {0};
    const uint64_t kernel_root = UINT64_C(0x900000);
    uint64_t active_root;

    memset(used, 0, sizeof(used));
    assert(nusantara_arm64_address_space_manager_init(&manager, &ops, NULL));
    assert(nusantara_arm64_address_space_create(&manager, &first, 1u) ==
           NUSANTARA_ARM64_AS_OK);
    assert(nusantara_arm64_address_space_create(&manager, &second, 2u) ==
           NUSANTARA_ARM64_AS_OK);

    assert(nusantara_arm64_address_space_switch(&manager, &first) ==
           NUSANTARA_ARM64_AS_OK);
    active_root = installed_root;

    /* Neither the active nor another registered user root is a kernel root. */
    assert(nusantara_arm64_address_space_deactivate(
               &manager, first.root_physical) ==
           NUSANTARA_ARM64_AS_INVALID_ARGUMENT);
    assert(manager.active == &first && installed_root == active_root);
    assert(nusantara_arm64_address_space_deactivate(
               &manager, second.root_physical) ==
           NUSANTARA_ARM64_AS_INVALID_ARGUMENT);
    assert(manager.active == &first && installed_root == active_root);

    assert(nusantara_arm64_address_space_deactivate(&manager, kernel_root) ==
           NUSANTARA_ARM64_AS_OK);
    assert(manager.active == NULL && installed_root == kernel_root);

    assert(nusantara_arm64_address_space_destroy(&manager, &first) ==
           NUSANTARA_ARM64_AS_OK);
    assert(nusantara_arm64_address_space_destroy(&manager, &second) ==
           NUSANTARA_ARM64_AS_OK);
    assert(manager.count == 0u && allocations == releases);
    puts("Phase 141: active and inactive managed user roots rejected; kernel-root deactivation and safe reclamation: PASS");
    return 0;
}
