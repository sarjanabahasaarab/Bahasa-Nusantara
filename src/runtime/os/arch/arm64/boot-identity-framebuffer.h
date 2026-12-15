/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_H
#define NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_H
#include "boot-identity-map.h"
#include "framebuffer-pmm.h"
typedef enum nusantara_arm64_boot_identity_framebuffer_status {
    NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_OK = 0,
    NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_INVALID_ARGUMENT,
    NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_INVALID_DESCRIPTOR,
    NUSANTARA_ARM64_BOOT_IDENTITY_FRAMEBUFFER_PLAN_ERROR
} nusantara_arm64_boot_identity_framebuffer_status_t;
/* Append the FDT framebuffer to a validated identity manifest. RAM-backed
 * framebuffer uses Normal-NC AttrIdx 2; non-RAM MMIO uses Device-nGnRE
 * AttrIdx 1. The framebuffer is never added to PMM by this operation. */
nusantara_arm64_boot_identity_framebuffer_status_t
nusantara_arm64_boot_identity_plan_append_framebuffer(
    nusantara_arm64_boot_identity_plan_t *plan,
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    nusantara_arm64_framebuffer_memory_kind_t memory_kind);
#endif
