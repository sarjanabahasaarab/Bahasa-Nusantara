#include "09-multiboot2-module.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t mbi[512];static size_t used;
static void u32(uint8_t*p,uint32_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);}
static void tag(uint32_t type,const void*payload,size_t payload_size){
 size_t size=8u+payload_size,aligned=(size+7u)&~(size_t)7u;
 u32(mbi+used,type);u32(mbi+used+4u,(uint32_t)size);
 if(payload_size)memcpy(mbi+used+8u,payload,payload_size);
 memset(mbi+used+size,0,aligned-size);used+=aligned;
}
static void module(uint32_t start,uint32_t end,const char*name){
 uint8_t payload[160];size_t n=strlen(name)+1u;
 u32(payload,start);u32(payload+4u,end);memcpy(payload+8u,name,n);
 tag(3u,payload,8u+n);
}
static void finish(void){
 tag(0u,0,0u);u32(mbi,(uint32_t)used);u32(mbi+4u,0u);
}
int main(void){
 nus_mb2_module out={0xaaaaaaaau,0xbbbbbbbbu,"unchanged"};
 module(0x00300000u,0x00301000u,"other-module");
 module(0x00302000u,0x00304000u,NUS_MB2_SYSTEM_SEED_NAME);finish();
 assert(nus_mb2_find_module(mbi,used,NUS_MB2_SYSTEM_SEED_NAME,&out)==NUS_MB2_MODULE_OK);
 assert(out.physical_start==0x00302000u&&out.physical_end==0x00304000u);
 assert(strcmp(out.command_line,NUS_MB2_SYSTEM_SEED_NAME)==0);
 nus_mb2_module previous=out;
 assert(nus_mb2_find_module(mbi,used-8u,NUS_MB2_SYSTEM_SEED_NAME,&out)==NUS_MB2_MODULE_MBI);
 assert(memcmp(&out,&previous,sizeof out)==0);
 used=0u;module(0x00300000u,0x00302000u,NUS_MB2_SYSTEM_SEED_NAME);
 module(0x00301000u,0x00303000u,"overlap");finish();
 assert(nus_mb2_find_module(mbi,used,NUS_MB2_SYSTEM_SEED_NAME,&out)==NUS_MB2_MODULE_OVERLAP);
 used=0u;module(0x00300000u,0x00301000u,NUS_MB2_SYSTEM_SEED_NAME);
 module(0x00302000u,0x00303000u,NUS_MB2_SYSTEM_SEED_NAME);finish();
 assert(nus_mb2_find_module(mbi,used,NUS_MB2_SYSTEM_SEED_NAME,&out)==NUS_MB2_MODULE_DUPLICATE);
 used=0u;module(0x00300000u,0x00301000u,"other-module");finish();
 assert(nus_mb2_find_module(mbi,used,NUS_MB2_SYSTEM_SEED_NAME,&out)==NUS_MB2_MODULE_MISSING);
 used=0u;module(0x00301000u,0x00301000u,NUS_MB2_SYSTEM_SEED_NAME);finish();
 assert(nus_mb2_find_module(mbi,used,NUS_MB2_SYSTEM_SEED_NAME,&out)==NUS_MB2_MODULE_RANGE);
 puts("[LULUS] Phase 648: bounded Multiboot2 module discovery, duplicate/range/overlap guards.");
 return 0;
}
