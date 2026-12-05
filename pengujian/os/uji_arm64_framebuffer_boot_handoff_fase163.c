/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-boot-handoff.h"
int nusantara_arm64_fdt_framebuffer_validate(
    const nusantara_arm64_fdt_framebuffer_t *framebuffer,
    uint64_t page_size, nusantara_os_memory_extent_t *reservation)
{
    if (framebuffer == 0 || reservation == 0 || page_size != 4096u ||
        framebuffer->byte_length != 8192u)
        return 0;
    reservation->base = UINT64_C(0x800000);
    reservation->length = 12288u;
    return 1;
}
int main(void)
{
    nusantara_arm64_fdt_framebuffer_t fb = {
        UINT64_C(0x800123), 8192u, 800u, 600u, 3200u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_os_memory_extent_t span = {UINT64_C(0x800000), 12288u};
    const nusantara_arm64_framebuffer_boot_handoff_t *handoff;
    nusantara_arm64_framebuffer_handoff_clear();
    handoff = nusantara_arm64_framebuffer_handoff_get();
    assert(handoff->state == NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT);
    assert(nusantara_arm64_framebuffer_handoff_publish(
        &fb, &span, NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY) ==
        NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_OK);
    handoff = nusantara_arm64_framebuffer_handoff_get();
    assert(handoff->state == NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_VALID);
    assert(handoff->framebuffer.physical_base == UINT64_C(0x800123));
    assert(handoff->physical_span.base == UINT64_C(0x800000));
    assert(handoff->physical_span.length == 12288u);
    assert(handoff->memory_kind == NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY);
    span.length = 8192u;
    assert(nusantara_arm64_framebuffer_handoff_publish(
        &fb, &span, NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY) ==
        NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_DESCRIPTOR_MISMATCH);
    assert(nusantara_arm64_framebuffer_handoff_get()->state ==
        NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT);
    assert(nusantara_arm64_framebuffer_handoff_publish(
        &fb, &span, (nusantara_arm64_framebuffer_memory_kind_t)99) ==
        NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_INVALID_ARGUMENT);
    nusantara_arm64_framebuffer_handoff_clear();
    assert(nusantara_arm64_framebuffer_handoff_get()->state ==
        NUSANTARA_ARM64_FRAMEBUFFER_HANDOFF_ABSENT);
    return 0;
}
