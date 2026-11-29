/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fdt-pmm-bootstrap.h"
#include "fdt-header.h"
#include "fdt-memory.h"
static void w32(uint8_t *p,uint32_t v){p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
static void w64(uint8_t *p,uint64_t v){w32(p,(uint32_t)(v>>32));w32(p+4,(uint32_t)v);}
int main(void){
 uint8_t fdt[320]={0};
 const char strings[]="#address-cells\0#size-cells\0device_type\0reg\0";
 uint32_t p=56u;
 nusantara_os_memory_extent_t ri[4],si[8],ro[4],so[12];
 const nusantara_os_memory_extent_t extra[]={{UINT64_C(0x40020000),UINT64_C(0x10000)}};
 size_t rn=0u,sn=0u;
 nusantara_os_physical_frame_allocator_t pmm={0};
 uint8_t bitmap[4096]={0};
 w32(fdt,0xd00dfeed);w32(fdt+4,sizeof(fdt));w32(fdt+8,56);
 w32(fdt+12,256);w32(fdt+16,240);w32(fdt+20,17);w32(fdt+24,16);
 w32(fdt+32,sizeof(strings));w32(fdt+36,176);
 w32(fdt+p,1);p+=4;fdt[p++]=0;p=(p+3u)&~3u;
 w32(fdt+p,3);w32(fdt+p+4,4);w32(fdt+p+8,0);p+=12;
 w32(fdt+p,3);w32(fdt+p+4,4);w32(fdt+p+8,15);p+=12;
 w32(fdt+p,1);p+=4;memcpy(fdt+p,"memory@40000000",16);p+=16;
 w32(fdt+p,3);w32(fdt+p+4,7);w32(fdt+p+8,27);p+=12;
 memcpy(fdt+p,"memory",7);p+=8;
 w32(fdt+p,3);w32(fdt+p+4,12);w32(fdt+p+8,39);p+=12;
 w64(fdt+p,UINT64_C(0x40000000));w32(fdt+p+8,0x04000000);p+=12;
 w32(fdt+p,2);p+=4;
 w32(fdt+p,1);p+=4;memcpy(fdt+p,"reserved-memory",16);p+=16;
 w32(fdt+p,1);p+=4;memcpy(fdt+p,"kernel@40000000",16);p+=16;
 w32(fdt+p,3);w32(fdt+p+4,12);w32(fdt+p+8,39);p+=12;
 w64(fdt+p,UINT64_C(0x40000000));w32(fdt+p+8,0x20000);p+=12;
 w32(fdt+p,2);p+=4;w32(fdt+p,2);p+=4;w32(fdt+p,9);
 memset(fdt+240,0,16);memcpy(fdt+256,strings,sizeof(strings));
 {
  uint32_t total=0u;
  nusantara_arm64_fdt_memory_result_t er={0u,0u};
  int ex;
  fprintf(stderr,"header=%d ",(int)nusantara_arm64_fdt_validate_header(fdt,sizeof(fdt),&total));
  ex=nusantara_arm64_fdt_extract_memory(fdt,sizeof(fdt),ri,4,si,8,&er);
  fprintf(stderr,"extract=%d total=%u mem=%zu res=%zu\\n",ex,total,er.memory_count,er.reserved_count);
 }
 {
  nusantara_arm64_fdt_pmm_status_t status=nusantara_arm64_fdt_pmm_bootstrap(
   fdt,sizeof(fdt),&pmm,bitmap,sizeof(bitmap),ri,4,si,8,ro,4,&rn,
   so,12,&sn,extra,1);
  if(status!=NUSANTARA_ARM64_FDT_PMM_OK) {
   fprintf(stderr,"Phase151 bootstrap status=%d rn=%zu sn=%zu\\n",(int)status,rn,sn);
   return 1;
  }
 }
 assert(rn==1u && ro[0].base==UINT64_C(0x40000000));
 assert(sn==1u); /* Adjacent reserved extents are coalesced. */
 assert(nusantara_os_pmm_total_frames(&pmm)==16384u);
 assert(nusantara_os_pmm_free_frames(&pmm)==16336u);
 assert(nusantara_os_pmm_free(&pmm,UINT64_C(0x40000000))==NUSANTARA_OS_PMM_RESERVED_FRAME);
 assert(nusantara_os_pmm_free(&pmm,UINT64_C(0x40020000))==NUSANTARA_OS_PMM_RESERVED_FRAME);
 puts("Phase 151: bounded FDT to normalized map to PMM bootstrap: PASS");
 return 0;
}
