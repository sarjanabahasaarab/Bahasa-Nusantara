/* SPDX-License-Identifier: Apache-2.0 */
#include "native-process-stack-abi.h"
static int user_address(uint64_t value) {
 return value>=UINT64_C(0x10000)&&value<UINT64_C(0x0000800000000000);
}
nus_x86_64_process_stack_abi_status nus_x86_64_process_stack_abi_build(
 uint64_t base,uint64_t top,nus_x86_64_process_stack_write_fn write_user,
 void *context,nus_x86_64_process_stack_abi *out) {
 uint64_t words[NUS_X86_64_PROCESS_STACK_ABI_WORDS]={0u,0u,0u,0u,0u,0u};
 uint64_t rsp;
 if(out==0)return NUS_X86_64_PROCESS_STACK_ABI_INVALID_ARGUMENT;
 *out=(nus_x86_64_process_stack_abi){0};
 if(write_user==0)return NUS_X86_64_PROCESS_STACK_ABI_INVALID_ARGUMENT;
 if(!user_address(base)||!user_address(top)||(base&UINT64_C(0xfff))!=0u||
    (top&UINT64_C(0xf))!=0u||top<=base||
    top-base<NUS_X86_64_PROCESS_STACK_ABI_BYTES)
  return NUS_X86_64_PROCESS_STACK_ABI_INVALID_RANGE;
 rsp=top-UINT64_C(48);
 if(rsp<base||!user_address(rsp)||(rsp&UINT64_C(0xf))!=0u)
  return NUS_X86_64_PROCESS_STACK_ABI_INVALID_RANGE;
 /* argc=0, argv[0]=NULL, envp[0]=NULL, auxv={AT_NULL,0};\n  * The final zero word initializes alignment padding as well. */
 if(write_user(context,rsp,words,sizeof(words))!=0)
  return NUS_X86_64_PROCESS_STACK_ABI_WRITE_FAILURE;
 out->stack_pointer=rsp;out->stack_top=top;
 out->argc=0u;out->argv=rsp+8u;out->envp=rsp+16u;
 out->auxv=rsp+24u;out->ready=1u;
 return NUS_X86_64_PROCESS_STACK_ABI_OK;
}
