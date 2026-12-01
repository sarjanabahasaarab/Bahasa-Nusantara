/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-pmm.h"

int main(void) {
    nusantara_arm64_fdt_framebuffer_t fb = {
        0x40001000u, 0x2000u, 32u, 16u, 128u,
        NUSANTARA_ARM64_FDT_FB_X8R8G8B8
    };
    nusantara_os_memory_extent_t ram[2] = {
        {0x40000000u, 0x10000u}, {0x50000000u, 0x10000u}
    };
    nusantara_os_memory_extent_t extra[2] = {{0u,0u},{0u,0u}};
    size_t count = 0u;
    nusantara_arm64_framebuffer_memory_kind_t kind = 0;
    assert(nusantara_arm64_framebuffer_pmm_prepare(&fb,4096u,ram,2u,
        extra,2u,&count,&kind)==NUSANTARA_ARM64_FRAMEBUFFER_PMM_OK);
    assert(kind==NUSANTARA_ARM64_FRAMEBUFFER_RAM_BACKED && count==1u);
    assert(extra[0].base==0x40001000u && extra[0].length==0x2000u);

    fb.physical_base=0x60000000u;
    count=0u; kind=0;
    assert(nusantara_arm64_framebuffer_pmm_prepare(&fb,4096u,ram,2u,
        extra,2u,&count,&kind)==NUSANTARA_ARM64_FRAMEBUFFER_PMM_OK);
    assert(kind==NUSANTARA_ARM64_FRAMEBUFFER_DEVICE_MEMORY && count==0u);

    fb.physical_base=0x4000f000u; fb.byte_length=0x3000u;
    count=0u; kind=0;
    assert(nusantara_arm64_framebuffer_pmm_prepare(&fb,4096u,ram,2u,
        extra,2u,&count,&kind)==NUSANTARA_ARM64_FRAMEBUFFER_PMM_PARTIAL_RAM_OVERLAP);
    assert(count==0u && kind==0);

    fb.physical_base=0x40001000u; fb.byte_length=0x2000u;
    count=2u; kind=0;
    assert(nusantara_arm64_framebuffer_pmm_prepare(&fb,4096u,ram,2u,
        extra,2u,&count,&kind)==NUSANTARA_ARM64_FRAMEBUFFER_PMM_CAPACITY);
    assert(count==2u && kind==0);
    return 0;
}
