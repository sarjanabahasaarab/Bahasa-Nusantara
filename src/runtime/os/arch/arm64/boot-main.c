/* SPDX-License-Identifier: Apache-2.0 */
#include <stddef.h>
#include <stdint.h>
#include "fdt-pmm-bootstrap.h"
#define FDT_MAX_BYTES (2u * 1024u * 1024u)
#define MAX_RAM 32u
#define MAX_RESERVED 128u
#define BITMAP_BYTES (64u * 1024u)
#define UART0 UINT64_C(0x09000000)
extern uint8_t _image_start[], _image_end[];
static nusantara_os_physical_frame_allocator_t allocator;
static uint8_t state_map[BITMAP_BYTES];
static nusantara_os_memory_extent_t ram_in[MAX_RAM], reserved_in[MAX_RESERVED];
static nusantara_os_memory_extent_t ram_out[MAX_RAM], reserved_out[MAX_RESERVED];
static void puts_uart(const char *s) {
 volatile uint32_t *flags=(volatile uint32_t *)(uintptr_t)(UART0+0x18u);
 volatile uint32_t *data=(volatile uint32_t *)(uintptr_t)UART0;
 while(*s) { while((*flags&(1u<<5))!=0u){} *data=(uint32_t)(uint8_t)*s++; }
}
static uint32_t be32(const uint8_t *p) {
 return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
static int make_extent(uint64_t start,uint64_t end,nusantara_os_memory_extent_t *out) {
 uint64_t lo=start&~UINT64_C(4095), hi;
 if(!out||end<=start||end>UINT64_MAX-4095u)return 0;
 hi=(end+4095u)&~UINT64_C(4095);
 if(hi<=lo)return 0;
 out->base=lo;out->length=hi-lo;return 1;
}
int nusantara_arm64_boot_main(uint64_t dtb_phys) {
 const uint8_t *dtb=(const uint8_t *)(uintptr_t)dtb_phys;
 uint32_t dtb_size;
 size_t ram_count=0u, reserved_count=0u;
 nusantara_os_memory_extent_t extra[2];
 uint64_t probe;
 if(!dtb_phys||(dtb_phys&7u)){puts_uart("NUSANTARA_ARM64_PMM_FAIL: DTB address\r\n");return 1;}
 dtb_size=be32(dtb+4u);
 if(dtb_size<40u||dtb_size>FDT_MAX_BYTES){puts_uart("NUSANTARA_ARM64_PMM_FAIL: DTB size\r\n");return 2;}
 /* Validate before addition: a wrapped DTB end could reserve unrelated RAM. */
 if(dtb_phys>UINT64_MAX-(uint64_t)dtb_size||
    !make_extent((uint64_t)(uintptr_t)_image_start,(uint64_t)(uintptr_t)_image_end,&extra[0])||
    !make_extent(dtb_phys,dtb_phys+(uint64_t)dtb_size,&extra[1])){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: reservation range\r\n");return 3;
 }
 if(nusantara_arm64_fdt_pmm_bootstrap(dtb,FDT_MAX_BYTES,&allocator,
   state_map,sizeof(state_map),ram_in,MAX_RAM,reserved_in,MAX_RESERVED,
   ram_out,MAX_RAM,&ram_count,reserved_out,MAX_RESERVED,&reserved_count,
   extra,2u)!=NUSANTARA_ARM64_FDT_PMM_OK){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: FDT/PMM bootstrap\r\n");return 4;
 }
 if(ram_count==0u||reserved_count<2u||nusantara_os_pmm_total_frames(&allocator)==0u||nusantara_os_pmm_free_frames(&allocator)==0u){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: empty PMM map\r\n");return 5;
 }
 if(nusantara_os_pmm_allocate(&allocator,&probe)!=NUSANTARA_OS_PMM_OK||
    nusantara_os_pmm_free(&allocator,probe)!=NUSANTARA_OS_PMM_OK){
  puts_uart("NUSANTARA_ARM64_PMM_FAIL: allocator smoke test\r\n");return 5;
 }
 puts_uart("NUSANTARA_ARM64_PMM_READY\r\n");
 return 0;
}
