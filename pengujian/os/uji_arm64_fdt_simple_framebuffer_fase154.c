/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "fdt-simple-framebuffer.h"

#define CAP 512u
static uint8_t blob[CAP];
static uint32_t structure_start, strings_start, strings_len;
static uint32_t strings[8];
static const char *names[] = {"#address-cells","#size-cells","compatible","reg","width","height","stride","format"};

static void put32(uint32_t v) {
    blob[structure_start++] = (uint8_t)(v >> 24);
    blob[structure_start++] = (uint8_t)(v >> 16);
    blob[structure_start++] = (uint8_t)(v >> 8);
    blob[structure_start++] = (uint8_t)v;
}
static void token(uint32_t v) { put32(v); }
static void prop(uint32_t name, const uint8_t *data, uint32_t length) {
    uint32_t i;
    token(3u); put32(length); put32(strings[name]);
    for (i=0;i<length;i++) blob[structure_start++]=data[i];
    while ((structure_start & 3u)!=0u) blob[structure_start++]=0u;
}
static void prop32(uint32_t name, uint32_t value) {
    uint8_t b[4]={(uint8_t)(value>>24),(uint8_t)(value>>16),
                  (uint8_t)(value>>8),(uint8_t)value};
    prop(name,b,4u);
}
static void prop64pair(uint32_t name, uint64_t a, uint64_t b) {
    uint8_t d[16]; unsigned i;
    for(i=0;i<8;i++){d[i]=(uint8_t)(a>>(56u-i*8u));d[8+i]=(uint8_t)(b>>(56u-i*8u));}
    prop(name,d,16u);
}
static void make_blob(void) {
    uint32_t i, off=0u, reserve=56u;
    memset(blob,0,sizeof(blob));
    for(i=0;i<8;i++){strings[i]=off;off+=(uint32_t)strlen(names[i])+1u;}
    strings_len=off;
    structure_start=reserve;
    token(1u); /* root */
    blob[structure_start++]=0u; /* empty root node name */
    while((structure_start & 3u)!=0u) blob[structure_start++]=0u;
    prop32(0u,2u); prop32(1u,2u);
    token(1u); /* framebuffer node */
    { const uint8_t node_name[]="framebuffer";
      uint32_t n; for(n=0;n<sizeof(node_name);++n) blob[structure_start++]=node_name[n];
      while((structure_start & 3u)!=0u) blob[structure_start++]=0u; }
    { const uint8_t c[]="vendor,simple-framebuffer\0simple-framebuffer";
      prop(2u,c,sizeof(c)); }
    prop64pair(3u,0x40000000u,640u*480u*4u);
    prop32(4u,640u); prop32(5u,480u); prop32(6u,640u*4u);
    { const uint8_t f[]="x8r8g8b8"; prop(7u,f,sizeof(f)); }
    token(2u); token(2u); token(9u);
    strings_start=structure_start;
    for(i=0;i<8;i++){memcpy(blob+strings_start+strings[i],names[i],strlen(names[i])+1u);}
    { uint32_t total=strings_start+strings_len, vals[9]={total,reserve,strings_start,40u,17u,16u,0u,strings_len,structure_start-reserve};
      unsigned j; for(j=0;j<9;j++){uint32_t v=vals[j];uint32_t at=4u+j*4u;blob[at]=(uint8_t)(v>>24);blob[at+1]=(uint8_t)(v>>16);blob[at+2]=(uint8_t)(v>>8);blob[at+3]=(uint8_t)v;} }
    blob[0]=0xd0;blob[1]=0x0d;blob[2]=0xfe;blob[3]=0xed;
    blob[8]=0;blob[9]=0;blob[10]=0;blob[11]=(uint8_t)reserve;
    blob[12]=(uint8_t)(strings_start>>24);blob[13]=(uint8_t)(strings_start>>16);blob[14]=(uint8_t)(strings_start>>8);blob[15]=(uint8_t)strings_start;
    blob[16]=0;blob[17]=0;blob[18]=0;blob[19]=40u;
    blob[32]=(uint8_t)(strings_len>>24);blob[33]=(uint8_t)(strings_len>>16);blob[34]=(uint8_t)(strings_len>>8);blob[35]=(uint8_t)strings_len;
    {uint32_t sl=structure_start-reserve;blob[36]=(uint8_t)(sl>>24);blob[37]=(uint8_t)(sl>>16);blob[38]=(uint8_t)(sl>>8);blob[39]=(uint8_t)sl;}
}
int main(void) {
    nusantara_arm64_fdt_framebuffer_t fb;
    nusantara_os_memory_extent_t reservation;
    make_blob();
    assert(nusantara_arm64_fdt_find_simple_framebuffer(blob,sizeof(blob),4096u,&fb,&reservation));
    assert(fb.physical_base==0x40000000u && fb.width==640u && fb.height==480u);
    assert(reservation.base==0x40000000u);
    assert(nusantara_arm64_fdt_probe_simple_framebuffer(
        blob,sizeof(blob),4096u,&fb,&reservation)==NUSANTARA_ARM64_FDT_FB_VALID);
    {
        uint32_t i;
        int changed=0;
        for(i=1u;i+18u<sizeof(blob);++i) {
            if(blob[i-1u]==0u && memcmp(blob+i,"simple-framebuffer",18u)==0) {
                blob[i]='X'; changed=1; break;
            }
        }
        assert(changed);
        assert(nusantara_arm64_fdt_probe_simple_framebuffer(
            blob,sizeof(blob),4096u,&fb,&reservation)==NUSANTARA_ARM64_FDT_FB_NOT_FOUND);
        assert(fb.width==0u && reservation.length==0u);
    }
    make_blob();
    blob[0]=0u;
    assert(nusantara_arm64_fdt_probe_simple_framebuffer(
        blob,sizeof(blob),4096u,&fb,&reservation)==NUSANTARA_ARM64_FDT_FB_INVALID);
    assert(!nusantara_arm64_fdt_find_simple_framebuffer(blob,sizeof(blob),4096u,&fb,&reservation));
    assert(fb.width==0u && reservation.length==0u);
    return 0;
}
