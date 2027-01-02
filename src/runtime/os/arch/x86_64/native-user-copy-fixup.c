/* SPDX-License-Identifier: Apache-2.0 */
#include "native-user-copy-fixup.h"
#define USER_TOP UINT64_C(0x0000800000000000)
#define PF_WRITE (UINT64_C(1)<<1)
#define PF_RESERVED (UINT64_C(1)<<3)
#define PF_INSTRUCTION (UINT64_C(1)<<4)
#define SCOPE_MAGIC UINT32_C(0x4e554346)
void nus_x86_64_user_copy_scope_init(nus_x86_64_user_copy_fault_scope *s){
 if(!s)return;
 s->fault_ip=0u;s->fixup_ip=0u;s->user_start=0u;s->user_end=0u;
 s->active=0u;s->direction=0u;s->magic=SCOPE_MAGIC;
}
static int canonical_kernel(uint64_t p){return p>=UINT64_C(0xffff800000000000);}
nus_x86_64_user_copy_fixup_status nus_x86_64_user_copy_scope_begin(
 nus_x86_64_user_copy_fault_scope *s,uint64_t fault_ip,uint64_t fixup_ip,
 uint64_t user_start,uint64_t length,nus_x86_64_user_copy_direction direction){
 uint64_t end;
 if(!s||s->magic!=SCOPE_MAGIC||!canonical_kernel(fault_ip)||!canonical_kernel(fixup_ip)||
    user_start==0u||user_start>=USER_TOP||length==0u||
    length>UINT64_MAX-user_start||direction>NUS_X86_64_USER_COPY_WRITE)
  return NUS_X86_64_USER_COPY_FIXUP_INVALID_ARGUMENT;
 end=user_start+length;
 if(end<=user_start||end>USER_TOP)return NUS_X86_64_USER_COPY_FIXUP_INVALID_ARGUMENT;
 if(s->active)return NUS_X86_64_USER_COPY_FIXUP_BUSY;
 s->fault_ip=fault_ip;s->fixup_ip=fixup_ip;s->user_start=user_start;
 s->user_end=end;s->direction=(uint32_t)direction;s->active=1u;
 return NUS_X86_64_USER_COPY_FIXUP_OK;
}
nus_x86_64_user_copy_fixup_status nus_x86_64_user_copy_page_fault(
 nus_x86_64_user_copy_fault_scope *s,uint64_t fault_ip,uint64_t fault_address,
 uint64_t error_code,uint16_t saved_cs,uint64_t *resume_ip){
 if(!s||s->magic!=SCOPE_MAGIC||!resume_ip)return NUS_X86_64_USER_COPY_FIXUP_INVALID_ARGUMENT;
 if(!s->active||fault_ip!=s->fault_ip||(saved_cs&3u)!=0u||
    fault_address<s->user_start||fault_address>=s->user_end||
    (error_code&PF_RESERVED)!=0u||(error_code&PF_INSTRUCTION)!=0u||
    (((error_code&PF_WRITE)!=0u)!=(s->direction==NUS_X86_64_USER_COPY_WRITE)))
  return NUS_X86_64_USER_COPY_FIXUP_NOT_HANDLED;
 *resume_ip=s->fixup_ip;
 return NUS_X86_64_USER_COPY_FIXUP_OK;
}
nus_x86_64_user_copy_fixup_status nus_x86_64_user_copy_scope_end(
 nus_x86_64_user_copy_fault_scope *s){
 if(!s||s->magic!=SCOPE_MAGIC||!s->active)return NUS_X86_64_USER_COPY_FIXUP_INVALID_ARGUMENT;
 s->active=0u;s->fault_ip=0u;s->fixup_ip=0u;s->user_start=0u;s->user_end=0u;s->direction=0u;
 return NUS_X86_64_USER_COPY_FIXUP_OK;
}
