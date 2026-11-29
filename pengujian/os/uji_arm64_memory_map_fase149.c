/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "memory-map.h"
static void w32(uint8_t*p,uint32_t v){p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
static void w64(uint8_t*p,uint64_t v){w32(p,(uint32_t)(v>>32));w32(p+4,(uint32_t)v);}
int main(void){
 nusantara_os_memory_extent_t ri[3]={{0x2000,0x1000},{0x1000,0x1000},{0x3000,0x1000}};
 nusantara_os_memory_extent_t si[3]={{0x2800,0x1000},{0x1800,0x1000},{0x8000,0x1000}},ro[4],so[8];
 size_t rn=0,sn=0,fn=0;uint8_t b[320]={0};
 assert(nusantara_arm64_memory_map_normalize(ri,3,si,3,ro,4,&rn,so,8,&sn)==NUSANTARA_ARM64_MEMORY_MAP_OK);
 assert(rn==1&&ro[0].base==0x1000&&ro[0].length==0x3000);
 assert(sn==1&&so[0].base==0x1800&&so[0].length==0x2000);
 assert(nusantara_arm64_memory_map_normalize(ri,3,si,3,ro,2,&rn,so,8,&sn)==NUSANTARA_ARM64_MEMORY_MAP_CAPACITY);
 w32(b,0xd00dfeed);w32(b+4,sizeof(b));w32(b+8,56);w32(b+12,288);w32(b+16,240);w32(b+20,17);w32(b+24,16);w32(b+32,1);w32(b+36,176);
 w64(b+240,0x40001000);w64(b+248,0x2000);w64(b+256,0);w64(b+264,0);
 assert(nusantara_arm64_fdt_extract_reserve_map(b,sizeof(b),so,8,&fn)==NUSANTARA_ARM64_MEMORY_MAP_OK);
 assert(fn==1&&so[0].base==0x40001000&&so[0].length==0x2000);
 puts("Phase 149: ARM64 FDT reserve map and memory normalization: PASS");return 0;
}
