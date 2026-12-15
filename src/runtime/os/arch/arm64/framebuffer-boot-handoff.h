/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FRAMEBUFFER_BOOT_HANDOFF_H
#define NUSANTARA_ARM64_FRAMEBUFFER_BOOT_HANDOFF_H
#include "framebuffer-pmm.h"
typedef enum nusantara_arm64_framebuffer_handoff_state {
    NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID = 1
} nusantara_arm64_framebuffer_handoff_state_t;
typedef enum nusantara_arm64_framebuffer_handoff_status {
    NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_OK = 0,
    NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_DESCRIPTOR_MISMATCH
} nusantara_arm64_framebuffer_handoff_status_t;
typedef struct nusantara_arm64_framebuffer_boot_handoff {
    nusantara_arm64_framebuffer_handoff_state_t state;
    nusantara_arm64_fdt_framebuffer_t framebuffer;
    nusantara_os_memory_extent_t physical_span;
    nusantara_arm64_framebuffer_memory_kind_t memory_kind;
} nusantara_arm64_framebuffer_boot_handoff_t;
/* Publish a validated FDT framebuffer for the later MMU/display boot stage. */
nusantara_arm64_framebuffer_handoff_status_t
nusantara_arm64_framebuffer_handoff_publish(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_os_memory_extent_t *reservation,
    nusantara_arm64_framebuffer_memory_kind_t memory_kind);
/* Clear the handoff when FDT contains no simple-framebuffer node. */
void nusantara_arm64_framebuffer_handoff_clear(void);
/* Returns a stable read-only pointer to the boot handoff singleton. */
const nusantara_arm64_framebuffer_boot_handoff_t *
nusantara_arm64_framebuffer_handoff_get(void);
#endif
