/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-boot-handoff.h"
#include "mmu.h"
static nusantara_arm64_framebuffer_boot_handoff_t handoff;
void nusantara_arm64_framebuffer_handoff_clear(void)
{
    handoff.state = NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT;
    handoff.framebuffer.physical_base = 0u;
    handoff.framebuffer.byte_length = 0u;
    handoff.framebuffer.width = 0u;
    handoff.framebuffer.height = 0u;
    handoff.framebuffer.stride = 0u;
    handoff.framebuffer.format = 0;
    handoff.physical_span.base = 0u;
    handoff.physical_span.length = 0u;
    handoff.memory_kind = 0;
}
nusantara_arm64_framebuffer_handoff_status_t
nusantara_arm64_framebuffer_handoff_publish(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    const nusantara_os_memory_extent_t *reservation,
    nusantara_arm64_framebuffer_memory_kind_t memory_kind)
{
    nusantara_os_memory_extent_t validated;
    nusantara_arm64_framebuffer_handoff_clear();
    if (framebuffer == 0 || reservation == 0 ||
        (memory_kind != NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED &&
         memory_kind != NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY) ||
        !nusantara_arm64_fdt_framebuffer_validate(
            framebuffer, NUSANTARA_ARM64_PAGE_SIZE, &validated))
        return NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_INVALID_ARGUMENT;
    if (reservation->base != validated.base ||
        reservation->length != validated.length)
        return NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_DESCRIPTOR_MISMATCH;
    handoff.framebuffer = *framebuffer;
    handoff.physical_span = validated;
    handoff.memory_kind = memory_kind;
    handoff.state = NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID;
    return NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_OK;
}
const nusantara_arm64_framebuffer_boot_handoff_t *
nusantara_arm64_framebuffer_handoff_get(void)
{
    return &handoff;
}
