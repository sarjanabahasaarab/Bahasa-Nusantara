/* SPDX-License-Identifier: Apache-2.0 */
#include "native-user-entry.h"
static int user_address(uint64_t a) {
 return a>=UINT64_C(0x10000)&&a<UINT64_C(0x0000800000000000);
}
int nus_x86_64_user_entry_prepare(const nus_x86_64_native_process_image *p,
 nus_x86_64_user_entry_context *out) {
 uint64_t rsp;
 if(p==0||out==0||p->initialized==0u||p->loaded==0u||
    !user_address(p->entry_point)||!user_address(p->user_stack_top)||
    (p->user_stack_top&15u)!=0u||p->user_stack_top<UINT64_C(0x10008))
  return -1;
 rsp=p->user_stack_top-8u;
 if(!user_address(rsp)||(rsp&15u)!=8u)return -1;
 out->iret.rip=p->entry_point;
 out->iret.cs=NUS_X86_64_USER_CODE_SELECTOR;
 out->iret.rflags=NUS_X86_64_USER_INITIAL_RFLAGS;
 out->iret.rsp=rsp;
 out->iret.ss=NUS_X86_64_USER_DATA_SELECTOR;
 out->initial_return_slot=rsp;
 out->initial_return_value=0u;
 out->ready_for_iret=0u;
 return 0;
}
