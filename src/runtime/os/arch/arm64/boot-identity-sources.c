/* SPDX-License-Identifier: Apache-2.0 */
#include "boot-identity-sources.h"
#include "boot-page-table-identity.h"
static void identity_uart_puts(const char *s)
{
#if defined(__aarch64__)
 volatile uint32_t *flags=(volatile uint32_t *)(uintptr_t)UINT64_C(0x09000018);
 volatile uint32_t *data=(volatile uint32_t *)(uintptr_t)UINT64_C(0x09000000);
 while(*s){
  uint32_t spin;
  for(spin=0u;spin<100000u;++spin){
   if((*flags&(1u<<5))==0u)break;
  }
  if(spin<100000u)*data=(uint32_t)(uint8_t)*s;
  ++s;
 }
#else
 (void)s;
#endif
}
static void zero_bytes(void *ptr, size_t size)
{
 unsigned char *p=(unsigned char *)ptr;size_t i;
 for(i=0u;i<size;++i)p[i]=0u;
}
static int range_end(uint64_t base,uint64_t length,uint64_t *end)
{
 if(length==0u||base>UINT64_MAX-length)return 0;
 *end=base+length;return 1;
}
static int overlaps(uint64_t a,uint64_t alen,uint64_t b,uint64_t blen)
{
 uint64_t ae,be;
 if(!range_end(a,alen,&ae)||!range_end(b,blen,&be))return 1;
 return a<be&&b<ae;
}
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build(
 const nusantara_arm64_boot_identity_sources_t *sources,
 nusantara_arm64_boot_identity_sources_result_t *result)
{
 nusantara_arm64_boot_identity_range_t ranges[3];
 uint64_t image_end,stack_end,dtb_end,dtb_page_end,dtb_page_base;
 uint32_t required;size_t count=0u;
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_BUILDER_ENTER\r\n");
 if(result!=0)zero_bytes(result, sizeof(*result));
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_RESULT_CLEARED\r\n");
 if(sources==0||result==0)return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_ARGUMENT;
 if((sources->image_base&UINT64_C(4095))!=0u||
    (sources->image_length&UINT64_C(4095))!=0u||
    !range_end(sources->image_base,sources->image_length,&image_end)||
    image_end>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_IMAGE;
 if((sources->stack_base&UINT64_C(15))!=0u||
    (sources->stack_length&UINT64_C(15))!=0u||
    !range_end(sources->stack_base,sources->stack_length,&stack_end)||
    sources->stack_base<sources->image_base||stack_end>image_end)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_STACK;
 if(!range_end(sources->dtb_base,sources->dtb_length,&dtb_end)||
    dtb_end>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT||
    dtb_end>UINT64_MAX-UINT64_C(4095))
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_DTB;
 dtb_page_base=sources->dtb_base&~UINT64_C(4095);
 dtb_page_end=(dtb_end+UINT64_C(4095))&~UINT64_C(4095);
 if(dtb_page_end<=dtb_page_base||dtb_page_end>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_DTB;
 if(overlaps(dtb_page_base,dtb_page_end-dtb_page_base,sources->image_base,sources->image_length)||
    overlaps(dtb_page_base,dtb_page_end-dtb_page_base,NUSANTARA_ARM64_BOOT_UART_BASE,NUSANTARA_ARM64_BOOT_UART_LENGTH)||
    overlaps(sources->image_base,sources->image_length,NUSANTARA_ARM64_BOOT_UART_BASE,NUSANTARA_ARM64_BOOT_UART_LENGTH))
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OVERLAP;
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_RANGES_VALID\r\n");
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_IMAGE_RANGE_BEGIN\r\n");
 ranges[count].role=NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE;
 ranges[count].virtual_base=sources->image_base;
 ranges[count].physical_base=sources->image_base;
 ranges[count].length=sources->image_length;
 ranges[count].attribute_index=0u;
 ++count;
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_IMAGE_RANGE_DONE\r\n");
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_DTB_RANGE_BEGIN\r\n");
 ranges[count].role=NUSANTARA_ARM64_BOOT_IDENTITY_DTB;
 ranges[count].virtual_base=dtb_page_base;
 ranges[count].physical_base=dtb_page_base;
 ranges[count].length=dtb_page_end-dtb_page_base;
 ranges[count].attribute_index=0u;
 ++count;
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_DTB_RANGE_DONE\r\n");
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_UART_RANGE_BEGIN\r\n");
 ranges[count].role=NUSANTARA_ARM64_BOOT_IDENTITY_UART;
 ranges[count].virtual_base=NUSANTARA_ARM64_BOOT_UART_BASE;
 ranges[count].physical_base=NUSANTARA_ARM64_BOOT_UART_BASE;
 ranges[count].length=NUSANTARA_ARM64_BOOT_UART_LENGTH;
 ranges[count].attribute_index=1u;
 ++count;
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_UART_RANGE_DONE\r\n");
 required=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_IMAGE)|
          NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_DTB)|
          NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_UART);
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_PLAN_BEGIN\r\n");
 if(nusantara_arm64_boot_identity_plan_build(ranges,count,required,&result->identity_plan)!=
    NUSANTARA_ARM64_BOOT_IDENTITY_OK)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_PLAN_ERROR;
 identity_uart_puts("NUSANTARA_ARM64_IDENTITY_PLAN_DONE\r\n");
 /* Only roles with distinct, validated mapping ranges count as covered.
  * Being physically inside the image is not enough: stack, BSS workspaces,
  * and page tables need explicit permissions and mappings before MMU entry. */
 result->covered_roles_mask=required;
 result->missing_roles_mask=
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_STACK)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_FDT_WORKSPACE);
 return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK;
}
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build_complete(
 const nusantara_arm64_boot_identity_sources_t *sources,
 uint64_t pool_base,uint64_t pool_pages,
 nusantara_arm64_boot_identity_sources_result_t *result)
{
 nusantara_arm64_boot_identity_sources_status_t status;
 nusantara_arm64_boot_identity_plan_t complete;
 uint32_t required;
 if(result!=0)zero_bytes(result, sizeof(*result));
 if(sources==0||result==0)return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_ARGUMENT;
 status=nusantara_arm64_boot_identity_sources_build(sources,result);
 if(status!=NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK)return status;
 if(pool_pages==0u||(pool_base&UINT64_C(4095))!=0u||
    pool_base>=NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT||
    pool_pages>UINT64_MAX/UINT64_C(4096)||
    pool_pages*UINT64_C(4096)>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT-pool_base)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL;
 required=result->identity_plan.present_mask|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
 if(nusantara_arm64_boot_page_table_identity_plan_build(
    result->identity_plan.ranges,result->identity_plan.count,
    pool_base,pool_pages,required,&complete)!=
    NUSANTARA_ARM64_BOOT_PAGE_TABLE_IDENTITY_OK)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL;
 if((complete.present_mask&required)!=required||
    complete.count!=result->identity_plan.count+1u)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INCOMPLETE_PLAN;
 result->identity_plan=complete;
 result->covered_roles_mask|=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
  NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
 result->missing_roles_mask&=~NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
  NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
 if(result->missing_roles_mask!=0u)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INCOMPLETE_PLAN;
 return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK;
}

nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build_linker(
 const nusantara_arm64_boot_identity_sources_t *sources,
 const nusantara_arm64_boot_identity_linker_layout_t *layout,
 nusantara_arm64_boot_identity_sources_result_t *result)
{
 nusantara_arm64_boot_identity_plan_t linker_plan;
 nusantara_arm64_boot_identity_range_t ranges[NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES];
 uint64_t image_end,stack_end,dtb_end,dtb_page_end,dtb_page_base;
 size_t i,count;
 uint32_t required;
 if(result!=0)zero_bytes(result,sizeof(*result));
 if(sources==0||layout==0||result==0)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_ARGUMENT;
 if((sources->image_base&UINT64_C(4095))!=0u||
    (sources->image_length&UINT64_C(4095))!=0u||
    !range_end(sources->image_base,sources->image_length,&image_end)||
    image_end>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_IMAGE;
 if((sources->stack_base&UINT64_C(4095))!=0u||
    (sources->stack_length&UINT64_C(4095))!=0u||
    !range_end(sources->stack_base,sources->stack_length,&stack_end)||
    sources->stack_base< sources->image_base||stack_end>image_end||
    sources->stack_base!=layout->stack_base||
    sources->stack_length!=layout->stack_length)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_STACK;
 if(!range_end(sources->dtb_base,sources->dtb_length,&dtb_end)||
    dtb_end>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT||
    dtb_end>UINT64_MAX-UINT64_C(4095))
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_DTB;
 dtb_page_base=sources->dtb_base&~UINT64_C(4095);
 dtb_page_end=(dtb_end+UINT64_C(4095))&~UINT64_C(4095);
 if(dtb_page_end<=dtb_page_base||
    dtb_page_end>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_DTB;
 if(nusantara_arm64_boot_identity_linker_plan_build(layout,&linker_plan)!=
    NUSANTARA_ARM64_BOOT_IDENTITY_LINKER_OK)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_LINKER_LAYOUT;
 if(linker_plan.count==0u||
    linker_plan.ranges[0].role!=NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_TEXT||
    linker_plan.ranges[0].virtual_base!=sources->image_base||
    (linker_plan.present_mask&
     NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_KERNEL_BSS))==0u)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_LINKER_LAYOUT;
 for(i=0u;i<linker_plan.count;++i){
  const nusantara_arm64_boot_identity_range_t *r=&linker_plan.ranges[i];
  if(r->physical_base<sources->image_base||r->physical_base>=image_end||
     r->length>image_end-r->physical_base)
   return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_LINKER_LAYOUT;
  ranges[i]=*r;
 }
 count=linker_plan.count;
 if(count+2u>NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_PLAN_ERROR;
 ranges[count].role=NUSANTARA_ARM64_BOOT_IDENTITY_DTB;
 ranges[count].virtual_base=dtb_page_base;
 ranges[count].physical_base=dtb_page_base;
 ranges[count].length=dtb_page_end-dtb_page_base;
 ranges[count].attribute_index=0u;
 ++count;
 ranges[count].role=NUSANTARA_ARM64_BOOT_IDENTITY_UART;
 ranges[count].virtual_base=NUSANTARA_ARM64_BOOT_UART_BASE;
 ranges[count].physical_base=NUSANTARA_ARM64_BOOT_UART_BASE;
 ranges[count].length=NUSANTARA_ARM64_BOOT_UART_LENGTH;
 ranges[count].attribute_index=1u;
 ++count;
 required=linker_plan.present_mask|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_DTB)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_UART);
 if(nusantara_arm64_boot_identity_plan_build(ranges,count,required,
      &result->identity_plan)!=NUSANTARA_ARM64_BOOT_IDENTITY_OK)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_PLAN_ERROR;
 /* The current boot allocator, bitmap, and FDT extent workspaces are static
  * zero-initialized kernel objects. The dedicated BSS mapping covers them
  * with RW+XN permissions, so these semantic roles are covered by BSS. */
 result->covered_roles_mask=result->identity_plan.present_mask|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PMM_METADATA)|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_FDT_WORKSPACE);
 result->missing_roles_mask=
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
 return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK;
}
nusantara_arm64_boot_identity_sources_status_t
nusantara_arm64_boot_identity_sources_build_linker_complete(
 const nusantara_arm64_boot_identity_sources_t *sources,
 const nusantara_arm64_boot_identity_linker_layout_t *layout,
 uint64_t pool_base,uint64_t pool_pages,
 nusantara_arm64_boot_identity_sources_result_t *result)
{
 nusantara_arm64_boot_identity_sources_status_t status;
 nusantara_arm64_boot_identity_range_t ranges[NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES];
 nusantara_arm64_boot_identity_plan_t complete;
 uint64_t pool_length;
 size_t i,count;
 uint32_t required;
 if(result!=0)zero_bytes(result,sizeof(*result));
 if(sources==0||layout==0||result==0)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_ARGUMENT;
 status=nusantara_arm64_boot_identity_sources_build_linker(sources,layout,result);
 if(status!=NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK)return status;
 if(pool_pages==0u||pool_pages>UINT64_MAX/UINT64_C(4096)||
    (pool_base&UINT64_C(4095))!=0u||
    pool_base>=NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL;
 pool_length=pool_pages*UINT64_C(4096);
 if(pool_length>NUSANTARA_ARM64_BOOT_IDENTITY_PA_LIMIT-pool_base)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL;
 count=result->identity_plan.count;
 if(count>=NUSANTARA_ARM64_BOOT_IDENTITY_MAX_RANGES)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_PLAN_ERROR;
 for(i=0u;i<count;++i)ranges[i]=result->identity_plan.ranges[i];
 ranges[count].role=NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES;
 ranges[count].virtual_base=pool_base;
 ranges[count].physical_base=pool_base;
 ranges[count].length=pool_length;
 ranges[count].attribute_index=0u;
 ++count;
 required=result->identity_plan.present_mask|
  NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
 if(nusantara_arm64_boot_identity_plan_build(ranges,count,required,&complete)!=
    NUSANTARA_ARM64_BOOT_IDENTITY_OK)
  return NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INVALID_PAGE_TABLE_POOL;
 result->identity_plan=complete;
 result->covered_roles_mask|=NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
  NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
 result->missing_roles_mask&=~NUSANTARA_ARM64_BOOT_IDENTITY_ROLE_BIT(
  NUSANTARA_ARM64_BOOT_IDENTITY_PAGE_TABLES);
 return result->missing_roles_mask==0u
  ? NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_OK
  : NUSANTARA_ARM64_BOOT_IDENTITY_SOURCES_INCOMPLETE_PLAN;
}
