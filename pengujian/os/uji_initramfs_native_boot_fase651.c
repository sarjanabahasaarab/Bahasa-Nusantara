#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define LIMIT 0x04000000u
#define PAGE 0x1000u
static uint8_t free_map[0x800], allocated_map[0x800];
static uint32_t free_count;
static void set(uint8_t *m,uint32_t i){m[i>>3]|=(uint8_t)(1u<<(i&7u));}
static int reserve(uint64_t start,uint64_t end){
 uint64_t first,limit,i;uint32_t remove=0u;
 if(start==0u||end<=start||end>LIMIT||end>UINT64_MAX-(PAGE-1u))return -1;
 first=(start&~(uint64_t)(PAGE-1u))/PAGE;
 limit=((end+PAGE-1u)&~(uint64_t)(PAGE-1u))/PAGE;
 if(limit<=first||limit>0x4000u)return -1;
 for(i=first;i<limit;++i){uint32_t f=(uint32_t)i;
  if((allocated_map[f>>3]&(1u<<(f&7u)))!=0u)return -2;
  if((free_map[f>>3]&(1u<<(f&7u)))!=0u)++remove;
 }
 if(free_count<remove)return -3;
 for(i=first;i<limit;++i){uint32_t f=(uint32_t)i;free_map[f>>3]&=(uint8_t)~(uint8_t)(1u<<(f&7u));}
 free_count-=remove;return 0;
}
int main(void){
 memset(free_map,0,sizeof free_map);memset(allocated_map,0,sizeof allocated_map);
 set(free_map,0x300);set(free_map,0x301);free_count=2u;
 assert(reserve(0x00300123u,0x00301fffu)==0&&free_count==0u);
 assert((free_map[0x300>>3]&(1u<<(0x300&7u)))==0u);
 memset(free_map,0,sizeof free_map);memset(allocated_map,0,sizeof allocated_map);
 set(free_map,0x300);set(free_map,0x301);set(allocated_map,0x301);free_count=2u;
 assert(reserve(0x00300000u,0x00302000u)==-2);
 assert((free_map[0x300>>3]&(1u<<(0x300&7u)))!=0u&&free_count==2u);
 memset(free_map,0,sizeof free_map);memset(allocated_map,0,sizeof allocated_map);
 set(free_map,0x300);free_count=1u;
 assert(reserve(0x00300000u,0x00302000u)==-4);
 assert((free_map[0x300>>3]&(1u<<(0x300&7u)))!=0u&&free_count==1u);
 assert(reserve(0x03fff000u,0x04001000u)==-1);
 puts("[LULUS] Phase 651: initramfs physical-range reservation preflight.");
 return 0;
}
