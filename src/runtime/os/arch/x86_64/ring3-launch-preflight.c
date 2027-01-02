/* SPDX-License-Identifier: Apache-2.0 */
#include "ring3-launch-preflight.h"
#include <stddef.h>
static int user_address(uint64_t a) {
 return a>=UINT64_C(0x10000)&&a<UINT64_C(0x0000800000000000);
}
static int executable_user_address(const nus_elf64_pmm_backend *elf,uint64_t a) {
 size_t i;
 if(elf==0||elf->pages==0||elf->committed==0u)return 0;
 for(i=0u;i<elf->page_count;i++) {
  const nus_elf64_pmm_page *p=&elf->pages[i];
  if(p->mapped!=0u&&p->executable!=0u&&a>=p->virtual_page&&
     a-p->virtual_page<NUS_X86_64_PT_PAGE_SIZE)return 1;
 }
 return 0;
}
static int valid_kernel_frame(const nus_x86_64_kernel_stack_pmm_t *kernel,uint64_t frame) {
 uint8_t bits;
 uint64_t limit;
 if(kernel==0)return 0;
 bits=kernel->physical_address_bits;
 /* x86-64 paging entries expose at most physical address bits 51:12. */
 if(bits<12u||bits>52u)return 0;
 limit=UINT64_C(1)<<bits;
 return frame!=0u&&(frame&(NUS_X86_64_PT_PAGE_SIZE-1u))==0u&&frame<limit;
}
static int writable_user_stack_address(const nus_x86_64_native_user_stack *s,uint64_t a) {
 uint64_t offset,index;
 if(s==0||s->mapped==0||s->page_count==0u||a<s->stack_base||a>=s->stack_top)
  return 0;
 offset=a-s->stack_base;
 index=offset/NUS_X86_64_PT_PAGE_SIZE;
 return index<s->page_count&&s->mapped[index]!=0u;
}
nus_x86_64_launch_status nus_x86_64_ring3_launch_preflight(
 const nus_x86_64_native_process_image *image,
 const nus_x86_64_user_entry_context *entry,
 const nus_x86_64_kernel_stack_pmm_t *kernel,
 const nus_x86_64_native_gdt_tss *gdt,
 nus_x86_64_ring3_launch_packet *out) {
 uint64_t top,bytes;
 size_t i;
 if(out==0)return NUS_X86_64_LAUNCH_INVALID_ARGUMENT;
 out->pml4_physical=0u;out->kernel_stack_top=0u;
 out->user_frame=(nus_x86_64_user_iret_frame){0};
 out->validated=0u;
 if(image==0||entry==0||kernel==0||gdt==0||
    image->initialized==0u||image->loaded==0u||
    image->elf_backend==0||image->user_stack==0)
  return NUS_X86_64_LAUNCH_INVALID_ARGUMENT;
 if(kernel->physical_address_bits<12u||kernel->physical_address_bits>52u)
  return NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID;
 /* All three allocators must enforce the same CPU physical-address limit.
  * Otherwise user ELF/stack frames may be allocated above the limit that
  * the active kernel page-table root and kernel stack can address. */
 if(image->elf_backend->physical_address_bits!=kernel->physical_address_bits||
    image->user_stack->physical_address_bits!=kernel->physical_address_bits)
  return NUS_X86_64_LAUNCH_IMAGE_MISMATCH;
 if(image->elf_backend->committed==0u||
    image->user_stack->initialized==0u||image->user_stack->active==0u||
    image->user_stack->mapped==0||image->user_stack->page_count==0u||
    image->user_stack->page_count>image->user_stack->capacity||
    image->user_stack->stack_top==0u||
    !valid_kernel_frame(kernel,image->elf_backend->pml4_physical)||
    image->elf_backend->pml4_physical!=image->user_stack->pml4_physical||
    image->elf_backend->pml4_physical!=kernel->pml4_physical)
  return NUS_X86_64_LAUNCH_IMAGE_MISMATCH;
 if(entry->ready_for_iret!=1u||entry->sysv_process_stack>1u||
    entry->iret.cs!=NUS_X86_64_USER_CODE_SELECTOR||
    entry->iret.ss!=NUS_X86_64_USER_DATA_SELECTOR||
    entry->iret.rflags!=NUS_X86_64_USER_INITIAL_RFLAGS||
    entry->iret.rip!=image->entry_point||
    !user_address(entry->iret.rip)||!user_address(entry->iret.rsp)||
    !executable_user_address(image->elf_backend,entry->iret.rip))
  return NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY;
 if(entry->sysv_process_stack!=0u) {
  if((entry->iret.rsp&15u)!=0u||
     entry->iret.rsp>UINT64_MAX-UINT64_C(48)||
     entry->iret.rsp+UINT64_C(48)!=image->user_stack->stack_top||
     !writable_user_stack_address(image->user_stack,entry->iret.rsp)||
     !writable_user_stack_address(image->user_stack,entry->iret.rsp+UINT64_C(40))||
     entry->initial_return_slot!=0u||entry->initial_return_value!=0u)
   return NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY;
 } else {
  if((entry->iret.rsp&15u)!=8u||
     entry->iret.rsp!=entry->initial_return_slot||
     entry->iret.rsp>UINT64_MAX-8u||
     entry->iret.rsp+8u!=image->user_stack->stack_top||
     !writable_user_stack_address(image->user_stack,entry->iret.rsp)||
     !user_address(entry->initial_return_slot)||
     entry->initial_return_value!=0u)
   return NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY;
 }
 if(kernel->initialized==0u||kernel->active==0u||
    kernel->page_table==0||kernel->page_count==0u||
    kernel->frame_storage==0||kernel->mapped_storage==0||
    kernel->page_count>kernel->capacity||
    kernel->stack_base<NUS_X86_64_KERNEL_STACK_HIGHER_HALF||
    (kernel->stack_base&(NUS_X86_64_PT_PAGE_SIZE-1u))!=0u)
  return NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID;
 if(kernel->page_count>UINT64_MAX/NUS_X86_64_PT_PAGE_SIZE)
  return NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID;
 bytes=(uint64_t)kernel->page_count*NUS_X86_64_PT_PAGE_SIZE;
 if(kernel->stack_base>UINT64_MAX-bytes)
  return NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID;
 top=kernel->stack_base+bytes;
 if((top&15u)!=0u||top<=kernel->stack_base||
    (top>>48)!=UINT64_C(0xffff)||((top>>47)&1u)==0u)
  return NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID;
 if(kernel->physical_address_bits<12u||kernel->physical_address_bits>52u)
  return NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID;
 for(i=0u;i<kernel->page_count;i++)
  if(!valid_kernel_frame(kernel,kernel->frame_storage[i])||
     kernel->mapped_storage[i]==0u)
   return NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID;
 if(gdt->initialized==0u||gdt->installed==0u||
    gdt->tss.rsp0!=top||gdt->tss_address<UINT64_C(0xffff800000000000)||
    (gdt->tss_address&15u)!=0u)
  return NUS_X86_64_LAUNCH_TSS_INVALID;
 out->pml4_physical=kernel->pml4_physical;
 out->kernel_stack_top=top;
 out->user_frame=entry->iret;
 out->validated=1u;
 return NUS_X86_64_LAUNCH_OK;
}
