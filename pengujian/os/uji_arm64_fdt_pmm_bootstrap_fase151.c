/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fdt-pmm-bootstrap.h"
static void w32(uint8_t*p,uint32_t v){p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
static void w64(uint8_t*p,uint64_t v){w32(p,(uint32_t)(v>>32));w32(p+4,(uint32_t)v);}
static void node(uint8_t*b,uint32_t*p,const char*n){
 size_t len=strlen(n)+1u; w32(b+*p,1u);*p+=4u;memcpy(b+*p,n,len);
 *p+=(uint32_t)((len+3u)&~3u);
}
static void prop32(uint8_t*b,uint32_t*p,uint32_t nameoff,uint32_t value){
 w32(b+*p,3u);w32(b+*p+4u,4u);w32(b+*p+8u,nameoff);
 w32(b+*p+12u,value);*p+=16u;
}
int main(void){
 uint8_t fdt[384]={0};
 uint8_t invalid_fdt[40]={0};
 uint8_t undersized_bitmap[1]={0};
 const char strings[]="#address-cells\0#size-cells\0device_type\0reg\0";
 uint32_t p=56u;
 nusantara_os_memory_extent_t ri[4],si[8],ro[4],so[12];
 const nusantara_os_memory_extent_t extra[]={{UINT64_C(0x40020000),UINT64_C(0x10000)}};
 const nusantara_os_memory_extent_t bad_extra[]={{UINT64_C(0x43fff000),UINT64_C(0x2000)}};
 size_t rn=0u,sn=0u,reserve_map_count=99u;
 nusantara_os_physical_frame_allocator_t pmm={0};
 nusantara_os_physical_frame_allocator_t failed_pmm={0};
 nusantara_os_physical_frame_allocator_t invalid_reservation_pmm={0};
 uint8_t bitmap[4096]={0};
 /* A failed call must clear output counts instead of leaking stale results. */
 rn=77u; sn=88u;
 assert(nusantara_arm64_fdt_pmm_bootstrap(invalid_fdt,sizeof(invalid_fdt),&pmm,
  bitmap,sizeof(bitmap),ri,4u,si,8u,ro,4u,&rn,so,12u,&sn,extra,1u)
  ==NUSANTARA_ARM64_FDT_PMM_FDT_ERROR);
 assert(rn==0u && sn==0u);
 node(fdt,&p,"");
 prop32(fdt,&p,0u,2u);
 prop32(fdt,&p,15u,1u);
 node(fdt,&p,"memory@40000000");
 w32(fdt+p,3u);w32(fdt+p+4u,7u);w32(fdt+p+8u,27u);
 memcpy(fdt+p+12u,"memory",7u);p+=20u;
 w32(fdt+p,3u);w32(fdt+p+4u,12u);w32(fdt+p+8u,39u);
 w64(fdt+p+12u,UINT64_C(0x40000000));w32(fdt+p+20u,0x04000000u);p+=24u;
 w32(fdt+p,2u);p+=4u;
 node(fdt,&p,"reserved-memory");
 node(fdt,&p,"kernel@40000000");
 w32(fdt+p,3u);w32(fdt+p+4u,12u);w32(fdt+p+8u,39u);
 w64(fdt+p+12u,UINT64_C(0x40000000));w32(fdt+p+20u,0x20000u);p+=24u;
 w32(fdt+p,2u);p+=4u;w32(fdt+p,2u);p+=4u;w32(fdt+p,2u);p+=4u;w32(fdt+p,9u);p+=4u;
 w32(fdt,0xd00dfeed);w32(fdt+4u,sizeof(fdt));w32(fdt+8u,56u);
 w32(fdt+12u,288u);w32(fdt+16u,256u);w32(fdt+20u,17u);w32(fdt+24u,16u);
 w32(fdt+32u,sizeof(strings));w32(fdt+36u,p-56u);
 /* One firmware reserve-map entry plus its 0,0 terminator. */
 w64(fdt+256u,UINT64_C(0x40030000));w64(fdt+264u,UINT64_C(0x1000));
 memset(fdt+272u,0,16u);memcpy(fdt+288u,strings,sizeof(strings));
 /* Capacity failure must clear a stale reserve-map count. */
 assert(nusantara_arm64_fdt_extract_reserve_map(fdt,sizeof(fdt),0,0u,
  &reserve_map_count)==NUSANTARA_ARM64_MEMORY_MAP_CAPACITY);
 assert(reserve_map_count==0u);
 /* A PMM initialization failure happens after map normalization. */
 rn=77u; sn=88u;
 assert(nusantara_arm64_fdt_pmm_bootstrap(fdt,sizeof(fdt),&failed_pmm,
  undersized_bitmap,sizeof(undersized_bitmap),ri,4u,si,8u,ro,4u,&rn,
  so,12u,&sn,extra,1u)==NUSANTARA_ARM64_FDT_PMM_BOOT_MEMORY_ERROR);
 assert(rn==0u && sn==0u);
 assert(!failed_pmm.initialized);
 /* Mandatory boot reservations must be wholly inside one RAM extent. */
 rn=77u; sn=88u;
 assert(nusantara_arm64_fdt_pmm_bootstrap(fdt,sizeof(fdt),&invalid_reservation_pmm,
  bitmap,sizeof(bitmap),ri,4u,si,8u,ro,4u,&rn,so,12u,&sn,bad_extra,1u)
  ==NUSANTARA_ARM64_FDT_PMM_MAP_ERROR);
 assert(rn==0u && sn==0u);
 assert(!invalid_reservation_pmm.initialized);
 assert(nusantara_arm64_fdt_pmm_bootstrap(fdt,sizeof(fdt),&pmm,
  bitmap,sizeof(bitmap),ri,4u,si,8u,ro,4u,&rn,so,12u,&sn,extra,1u)
  ==NUSANTARA_ARM64_FDT_PMM_OK);
 assert(rn==1u && ro[0].base==UINT64_C(0x40000000));
 assert(sn==1u); /* Adjacent reserved extents are coalesced. */
 assert(nusantara_os_pmm_total_frames(&pmm)==16384u);
 assert(nusantara_os_pmm_free_frames(&pmm)==16335u);
 assert(nusantara_os_pmm_free(&pmm,UINT64_C(0x40000000))==NUSANTARA_OS_PMM_RESERVED_FRAME);
 assert(nusantara_os_pmm_free(&pmm,UINT64_C(0x40020000))==NUSANTARA_OS_PMM_RESERVED_FRAME);
 assert(nusantara_os_pmm_free(&pmm,UINT64_C(0x40030000))==NUSANTARA_OS_PMM_RESERVED_FRAME);
 puts("Phase 151: bounded FDT to normalized map to PMM bootstrap: PASS");
 return 0;
}
