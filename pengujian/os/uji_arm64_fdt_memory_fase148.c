/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fdt-memory.h"

static void w32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16);
    p[2]=(uint8_t)(v>>8); p[3]=(uint8_t)v;
}
static void w64(uint8_t *p, uint64_t v) {
    w32(p,(uint32_t)(v>>32)); w32(p+4,(uint32_t)v);
}
int main(void) {
    uint8_t b[320] = {0};
    uint8_t original[320];
    const char strings[] = "#address-cells\0#size-cells\0device_type\0reg\0";
    /* FDT header; structure starts at 56, strings follow reserve map at 256. */
    uint32_t s=56, p=s, device_type_length_field, device_type_data;
    nusantara_os_memory_extent_t ram[2], reserved[2];
    nusantara_arm64_fdt_memory_result_t result={0};
    w32(b,0xd00dfeed); w32(b+4,sizeof(b)); w32(b+8,s);
    w32(b+12,272); w32(b+16,256); w32(b+20,17); w32(b+24,16);
    w32(b+32,sizeof(strings)); w32(b+36,176);
    /* root */
    w32(b+p,1); p+=4; b[p++]=0; p=(p+3u)&~3u;
    w32(b+p,3); w32(b+p+4,4); w32(b+p+8,0); w32(b+p+12,2); p+=16; /* #address-cells=2 */
    w32(b+p,3); w32(b+p+4,4); w32(b+p+8,15); w32(b+p+12,1); p+=16; /* #size-cells=1 */
    /* memory@40000000 */
    w32(b+p,1); p+=4; memcpy(b+p,"memory@40000000",16); p+=16;
    w32(b+p,3); device_type_length_field=p+4u; device_type_data=p+12u; w32(b+p+4,7); w32(b+p+8,27); p+=12; /* device_type */
    memcpy(b+p,"memory",7); p+=8;
    w32(b+p,3); w32(b+p+4,12); w32(b+p+8,39); p+=12; /* reg */
    w64(b+p,0x40000000); w32(b+p+8,0x04000000); p+=12;
    w32(b+p,2); p+=4;
    /* reserved-memory uses same cell widths; one child region */
    w32(b+p,1); p+=4; memcpy(b+p,"reserved-memory",16); p+=16;
    w32(b+p,1); p+=4; memcpy(b+p,"kernel@40000000",16); p+=16;
    w32(b+p,3); w32(b+p+4,12); w32(b+p+8,39); p+=12;
    w64(b+p,0x40000000); w32(b+p+8,0x20000); p+=12;
    w32(b+p,2); p+=4; w32(b+p,2); p+=4; w32(b+p,2); p+=4; w32(b+p,9); p+=4;
    /* reserve map terminator */
    w32(b+36,p-s);
    memset(b+256,0,16);
    memcpy(b+272,strings,sizeof(strings));
    w32(b+4,sizeof(b));
    assert(nusantara_arm64_fdt_extract_memory(b,sizeof(b),ram,2,reserved,2,&result));
    assert(result.memory_count==1 && result.reserved_count==1);
    assert(ram[0].base==0x40000000 && ram[0].length==0x04000000);
    assert(reserved[0].base==0x40000000 && reserved[0].length==0x20000);
    /* Duplicate device_type on one node is malformed and ambiguous. */
    memcpy(original, b, sizeof(b));
    {
        uint32_t insert_at = device_type_data + 8u;
        uint32_t old_end = p;
        memmove(b + insert_at + 20u, b + insert_at, old_end - insert_at);
        w32(b + insert_at, 3u);
        w32(b + insert_at + 4u, 7u);
        w32(b + insert_at + 8u, 27u);
        memcpy(b + insert_at + 12u, "memory", 7u);
        b[insert_at + 19u] = 0u;
        p += 20u;
        w32(b + 36u, p - s);
        assert(!nusantara_arm64_fdt_extract_memory(b,sizeof(b),ram,2,reserved,2,&result));
        assert(result.memory_count==0 && result.reserved_count==0);
        /* Restore the complete known-good fixture, including all padding. */
        memcpy(b, original, sizeof(b));
        p = old_end;
        w32(b + 36u, p - s);
    }
    w32(b+device_type_length_field,8u);
    b[device_type_data+7u]=88u;
    assert(!nusantara_arm64_fdt_extract_memory(b,sizeof(b),ram,2,reserved,2,&result));
    assert(result.memory_count==0 && result.reserved_count==0);
    w32(b+device_type_length_field,7u);
    b[device_type_data+7u]=0u;
    assert(nusantara_arm64_fdt_extract_memory(b,sizeof(b),ram,2,reserved,2,&result));
    /* FDT_END is the final structure token; reject even a trailing FDT_NOP. */
    w32(b+p,4u);
    w32(b+36,(p+4u)-s);
    assert(!nusantara_arm64_fdt_extract_memory(b,sizeof(b),ram,2,reserved,2,&result));
    assert(result.memory_count==0 && result.reserved_count==0);
    w32(b+36,p-s);
    assert(nusantara_arm64_fdt_extract_memory(b,sizeof(b),ram,2,reserved,2,&result));
    /* A failed extraction must retract counts from the prior successful call. */
    assert(!nusantara_arm64_fdt_extract_memory(b,64,ram,2,reserved,2,&result));
    assert(result.memory_count==0 && result.reserved_count==0);
    /* A declared structure block shorter than one token must be rejected
     * without reading four bytes beyond that block. */
    w32(b+36,2u);
    result.memory_count=91u;
    result.reserved_count=92u;
    assert(!nusantara_arm64_fdt_extract_memory(b,sizeof(b),ram,2,reserved,2,&result));
    assert(result.memory_count==0 && result.reserved_count==0);
    /* Reject a second root node even when the original root was valid. */
    w32(b+p-4u,1u);       /* Replace FDT_END with BEGIN_NODE. */
    w32(b+p,0u);          /* Empty node name. */
    w32(b+p+4u,2u);       /* END_NODE. */
    w32(b+p+8u,9u);       /* FDT_END. */
    w32(b+36,(p+12u)-s);
    result.memory_count=93u;
    result.reserved_count=94u;
    assert(!nusantara_arm64_fdt_extract_memory(b,sizeof(b),ram,2,reserved,2,&result));
    assert(result.memory_count==0 && result.reserved_count==0);
    puts("Phase 148/158/161: ARM64 FDT structure termination validation: PASS");
    return 0;
}
