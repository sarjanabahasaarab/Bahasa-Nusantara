/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "mmu-transition-preflight.h"
#define PAGE 4096u
static uint64_t root[512],pages[16][512],phys[16];static size_t used;
static int alloc(void *ctx,nusantara_arm64_page_table_t *t){size_t i;(void)ctx;if(t->physical_address){for(i=0;i<used;i++)if(phys[i]==t->physical_address){t->entries=pages[i];return 1;}return 0;}if(used==16)return 0;phys[used]=UINT64_C(0x801000)+(uint64_t)used*PAGE;t->physical_address=phys[used];t->entries=pages[used];memset(t->entries,0,sizeof pages[0]);used++;return 1;}
int main(void){nusantara_arm64_mmu_t m;nusantara_arm64_boot_identity_plan_t p;nusantara_arm64_boot_identity_range_t r[4];uint32_t req=0;size_t i;memset(root,0,sizeof root);memset(pages,0,sizeof pages);used=0;assert(nusantara_arm64_mmu_init(&m,root,0x800000,alloc,0)==1);
r[0]=(nusantara_arm64_boot_identity_range_t){NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE,0x40000000,0x40000000,2u*PAGE,0};r[1]=(nusantara_arm64_boot_identity_range_t){NUSANTARA_ARM64_BOOT_IDENTITY_STACK,0x40002000,0x40002000,PAGE,0};r[2]=(nusantara_arm64_boot_identity_range_t){NUSANTARA_ARM64_BOOT_IDENTITY_UART,0x09000000,0x09000000,PAGE,1};r[3]=(nusantara_arm64_boot_identity_range_t){NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES,0x800000,0x800000,16u*PAGE,0};for(i=0;i<4;i++)req|=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(r[i].role);assert(nusantara_arm64_boot_identity_plan_build(r,4,req,&p)==NUSANTARA_ARM64_BOOT_IDENTITY_OK);
for(i=0;i<p.count;i++){uint64_t o;const nusantara_arm64_boot_identity_range_t *x=&p.ranges[i];for(o=0;o<x->length;o+=PAGE){int ok=x->attribute_index==1?nusantara_arm64_mmu_map_device_page(&m,x->virtual_base+o,x->physical_base+o):nusantara_arm64_mmu_map_page(&m,x->virtual_base+o,x->physical_base+o,NUSANTARA_ARM64_PAGE_KERNEL_RW,x->role==NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE);assert(ok==NUSANTARA_ARM64_MMU_OK);}}
assert(nusantara_arm64_mmu_transition_preflight(&m,&p,0x800000,req,0x40000000,2048,0x40002000,PAGE,0x40000000,PAGE)==NUSANTARA_ARM64_MMU_TRANSITION_READY);
assert(nusantara_arm64_mmu_transition_preflight(&m,&p,0x804000,req,0x40000000,2048,0x40002000,PAGE,0x40000000,PAGE)==NUSANTARA_ARM64_MMU_TRANSITION_ROOT_MISMATCH);
assert(nusantara_arm64_mmu_transition_preflight(&m,&p,0x800000,req,0x40000001,2048,0x40002000,PAGE,0x40000000,PAGE)==NUSANTARA_ARM64_MMU_TRANSITION_EXCEPTION_NOT_READY);return 0;}
