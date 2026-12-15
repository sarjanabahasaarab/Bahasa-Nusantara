/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "fdt-framebuffer.h"

int main(void)
{
    nusantara_arm64_fdt_framebuffer_t fb = {
        0x40000000u, 640u * 480u * 4u, 640u, 480u, 640u * 4u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_os_memory_extent_t out = {1u, 1u};
    assert(nusantara_arm64_fdt_framebuffer_validate(&fb, 4096u, &out));
    assert(out.base == 0x40000000u);
    assert(out.length == 640u * 480u * 4u);
    fb.stride = 100u;
    assert(!nusantara_arm64_fdt_framebuffer_validate(&fb, 4096u, &out));
    assert(out.base == 0u && out.length == 0u);
    fb.stride = 640u * 4u;
    fb.byte_length = 100u;
    assert(!nusantara_arm64_fdt_framebuffer_validate(&fb, 4096u, &out));
    fb.byte_length = 640u * 480u * 4u;
    fb.format = (nusantara_arm64_fdt_fb_format_t)99;
    assert(!nusantara_arm64_fdt_framebuffer_validate(&fb, 4096u, &out));
    fb.format = NUSANTARA_ARM64_FDT_FB_X8R8G8B8;
    fb.physical_base = UINT64_MAX - 100u;
    assert(!nusantara_arm64_fdt_framebuffer_validate(&fb, 4096u, &out));
    assert(out.base == 0u && out.length == 0u);
    return 0;
}
