/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_LAYOUT_H
#define NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_LAYOUT_H
#include "boot-identity-map.h"
typedef struct nusantara_arm64_boot_identity_linker_layout {
    uint64_t text_base, text_length;
    uint64_t rodata_base, rodata_length;
    uint64_t data_base, data_length;
    uint64_t stack_base, stack_length;
    uint64_t bss_base, bss_length;
} nusantara_arm64_boot_identity_linker_layout_t;
typedef enum nusantara_arm64_boot_identity_linker_status {
    NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_OK = 0,
    NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_ARGUMENT,
    NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_RANGE,
    NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_INVALID_ORDER,
    NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_PLAN_ERROR
} nusantara_arm64_boot_identity_linker_status_t;
/* Convert page-aligned linker symbols into distinct identity ranges.
 * Empty optional rodata/data/BSS sections are omitted. Text and stack
 * must exist. No memory is allocated and no PTEs/MMU state are changed. */
nusantara_arm64_boot_identity_linker_status_t
nusantara_arm64_boot_identity_linker_plan_build(
    const nusantara_arm64_boot_identity_linker_layout_t *layout,
    nusantara_arm64_boot_identity_plan_t *plan);
#endif
