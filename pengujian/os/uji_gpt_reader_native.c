#include "../../src/runtime/os/components/19-gpt-reader.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void put64(uint8_t *p, uint64_t v) { put32(p,(uint32_t)v); put32(p+4u,(uint32_t)(v>>32)); }

static void make_header(uint8_t *s, size_t sector_size) {
    memset(s,0,sector_size);
    memcpy(s,"EFI PART",8u);
    put32(s+8u,0x00010000u); put32(s+12u,92u);
    put64(s+24u,1u); put64(s+32u,99u);
    put64(s+40u,34u); put64(s+48u,90u);
    put64(s+72u,2u); put32(s+80u,4u); put32(s+84u,128u);
    put32(s+88u,0u);
    put32(s+16u,nus_gpt_crc32(s,92u));
}
static void make_entry(uint8_t *e, uint64_t first, uint64_t last, uint8_t id) {
    memset(e,0,128u); e[0]=0xA2u; e[16]=id; put64(e+32u,first); put64(e+40u,last);
}

int main(void) {
    uint8_t sector[512], entries[512];
    nus_gpt_header_info h;
    uint32_t active=77u;
    make_header(sector,sizeof sector);
    assert(nus_gpt_header_validate(sector,sizeof sector,1u,100u,&h)==NUS_GPT_OK);
    make_entry(entries,34u,40u,1u);
    make_entry(entries+128u,41u,50u,2u);
    memset(entries+256u,0,256u);
    h.entries_crc32=nus_gpt_crc32(entries,512u);
    assert(nus_gpt_entries_validate(entries,sizeof entries,&h,&active)==NUS_GPT_OK);
    assert(active==2u);
    assert(nus_gpt_entries_validate(entries,511u,&h,&active)==NUS_GPT_TRUNCATED_ENTRIES);
    entries[0]^=1u;
    assert(nus_gpt_entries_validate(entries,sizeof entries,&h,&active)==NUS_GPT_BAD_ENTRY_CRC);
    entries[0]^=1u;
    h.entries_crc32=nus_gpt_crc32(entries,sizeof entries);
    put64(entries+128u+32u,40u);
    h.entries_crc32=nus_gpt_crc32(entries,sizeof entries);
    assert(nus_gpt_entries_validate(entries,sizeof entries,&h,&active)==NUS_GPT_PARTITION_OVERLAP);
    make_header(sector,sizeof sector);
    put64(sector+72u,34u);
    put32(sector+16u,0u);
    put32(sector+16u,nus_gpt_crc32(sector,92u));
    assert(nus_gpt_header_validate(sector,sizeof sector,1u,100u,&h)==NUS_GPT_BAD_GEOMETRY);
    make_header(sector,sizeof sector);
    sector[16]^=1u;
    assert(nus_gpt_header_validate(sector,sizeof sector,1u,100u,&h)==NUS_GPT_BAD_HEADER_CRC);
    assert(nus_gpt_header_validate(NULL,sizeof sector,1u,100u,&h)==NUS_GPT_INVALID_ARGUMENT);
    puts("[LULUS] GPT reader native: header CRC, entry CRC, geometry, bounds, overlap.");
    return 0;
}
