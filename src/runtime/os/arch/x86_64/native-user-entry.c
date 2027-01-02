/* SPDX-License-Identifier: Apache-2.0 */
#include "native-user-entry.h"
static int user_address(uint64_t a) {
 return a>=UINT64_C(0x10000)&&a<UINT64_C(0x0000800000000000);
}
static int executable_entry(const nus_elf64_pmm_backend *b,uint64_t entry) {
 size_t i;
 if(b==0||b->committed==0u||b->pages==0)return 0;
 for(i=0u;i<b->page_count;i++) {
  const nus_elf64_pmm_page *p=&b->pages[i];
  if(p->mapped!=0u&&p->executable!=0u&&entry>=p->virtual_page&&
     entry-p->virtual_page<UINT64_C(4096))return 1;
 }
 return 0;
}
/* Validate every page touched by the complete initial user-stack payload.
 * stack_top is exclusive: a page beginning exactly at stack_top is not part
 * of the range and must not be required to be mapped. */
static int mapped_user_stack_range(const nus_x86_64_native_user_stack *s,
 uint64_t address,uint64_t length) {
 uint64_t end,first,last,page;
 if(s==0||s->initialized==0u||s->active==0u||s->mapped==0||
    s->page_count==0u||s->page_count>s->capacity||length==0u||
    s->stack_top<=s->stack_base||address<s->stack_base||
    address>=s->stack_top||length>UINT64_MAX-address)
  return 0;
 end=address+length;
 if(end> s->stack_top||end<=address)return 0;
 first=(address-s->stack_base)/UINT64_C(4096);
 last=(end-UINT64_C(1)-s->stack_base)/UINT64_C(4096);
 if(last>=s->page_count)return 0;
 for(page=first;page<=last;page++)
  if(s->mapped[page]==0u)return 0;
 return 1;
}
int nus_x86_64_user_entry_prepare(const nus_x86_64_native_process_image *p,
 nus_x86_64_user_entry_context *out) {
 const nus_x86_64_native_user_stack *s;
 uint64_t rsp;
 if(out==0)return -1;
 *out=(nus_x86_64_user_entry_context){0};
 if(p==0||p->initialized==0u||p->loaded==0u||
    p->user_stack==0||p->elf_backend==0)return -1;
 s=p->user_stack;
 if(s->stack_top!=p->user_stack_top||
    !user_address(p->entry_point)||!user_address(s->stack_top)||
    (s->stack_top&15u)!=0u||s->stack_top<s->stack_base||
    s->stack_top-s->stack_base<UINT64_C(8)||
    !executable_entry(p->elf_backend,p->entry_point))return -1;
 rsp=s->stack_top-UINT64_C(8);
 if(!user_address(rsp)||(rsp&15u)!=8u||
    !mapped_user_stack_range(s,rsp,UINT64_C(8)))return -1;
 out->iret.rip=p->entry_point;
 out->iret.cs=NUS_X86_64_USER_CODE_SELECTOR;
 out->iret.rflags=NUS_X86_64_USER_INITIAL_RFLAGS;
 out->iret.rsp=rsp;
 out->iret.ss=NUS_X86_64_USER_DATA_SELECTOR;
 out->initial_return_slot=rsp;
 out->initial_return_value=0u;
 out->ready_for_iret=0u;
 out->sysv_process_stack=0u;
 return 0;
}

int nus_x86_64_user_entry_prepare_sysv(
 const nus_x86_64_native_process_image *p,
 const nus_x86_64_process_stack_abi *abi,
 nus_x86_64_user_entry_context *out) {
 const nus_x86_64_native_user_stack *s;
 if(out==0)return -1;
 *out=(nus_x86_64_user_entry_context){0};
 if(p==0||abi==0||p->initialized==0u||p->loaded==0u||
    p->user_stack==0||p->elf_backend==0||abi->ready==0u)return -1;
 s=p->user_stack;
 if(s->stack_top!=p->user_stack_top||
    abi->stack_top!=s->stack_top||abi->stack_pointer<s->stack_base||
    abi->stack_pointer>=abi->stack_top||(abi->stack_pointer&15u)!=0u||
    abi->stack_top-abi->stack_pointer!=UINT64_C(48)||
    abi->argc!=0u||abi->argv!=abi->stack_pointer+8u||
    abi->envp!=abi->stack_pointer+16u||abi->auxv!=abi->stack_pointer+24u||
    !user_address(p->entry_point)||!executable_entry(p->elf_backend,p->entry_point)||
    !mapped_user_stack_range(s,abi->stack_pointer,UINT64_C(48)))
  return -1;
 out->iret.rip=p->entry_point;
 out->iret.cs=NUS_X86_64_USER_CODE_SELECTOR;
 out->iret.rflags=NUS_X86_64_USER_INITIAL_RFLAGS;
 out->iret.rsp=abi->stack_pointer;
 out->iret.ss=NUS_X86_64_USER_DATA_SELECTOR;
 out->initial_return_slot=0u;
 out->initial_return_value=0u;
 out->ready_for_iret=1u;
 out->sysv_process_stack=1u;
 return 0;
}

int nus_x86_64_user_entry_seed_return(nus_x86_64_user_entry_context *e,
 nus_x86_64_user_slot_write_fn write_slot,void *context) {
 if(e==0||write_slot==0||e->ready_for_iret!=0u||e->sysv_process_stack!=0u||
    !user_address(e->initial_return_slot)||
    (e->initial_return_slot&15u)!=8u||e->iret.rsp!=e->initial_return_slot||
    e->initial_return_value!=0u)return -1;
 if(write_slot(context,e->initial_return_slot,e->initial_return_value)!=0)
  return -1;
 e->ready_for_iret=1u;
 return 0;
}
