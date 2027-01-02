/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include "native-user-copy-fixup.h"
int main(void){
 nus_x86_64_user_copy_fault_scope s;uint64_t resume=0;
 nus_x86_64_user_copy_scope_init(&s);
 assert(nus_x86_64_user_copy_scope_begin(&s,UINT64_C(0xffff800000001000),UINT64_C(0xffff800000001100),0x400000u,16u,NUS_X86_64_USER_COPY_READ)==NUS_X86_64_USER_COPY_FIXUP_OK);
 assert(nus_x86_64_user_copy_scope_begin(&s,UINT64_C(0xffff800000001000),UINT64_C(0xffff800000001100),0x400000u,16u,NUS_X86_64_USER_COPY_READ)==NUS_X86_64_USER_COPY_FIXUP_BUSY);
 assert(nus_x86_64_user_copy_page_fault(&s,UINT64_C(0xffff800000001000),0x400008u,0u,0x08u,&resume)==NUS_X86_64_USER_COPY_FIXUP_OK);
 assert(resume==UINT64_C(0xffff800000001100));
 assert(nus_x86_64_user_copy_page_fault(&s,UINT64_C(0xffff800000001000),0x500000u,0u,0x08u,&resume)==NUS_X86_64_USER_COPY_FIXUP_NOT_HANDLED);
 assert(nus_x86_64_user_copy_page_fault(&s,UINT64_C(0xffff800000001000),0x400008u,1u<<4,0x08u,&resume)==NUS_X86_64_USER_COPY_FIXUP_NOT_HANDLED);
 assert(nus_x86_64_user_copy_page_fault(&s,UINT64_C(0xffff800000001000),0x400008u,0u,0x1bu,&resume)==NUS_X86_64_USER_COPY_FIXUP_NOT_HANDLED);
 assert(nus_x86_64_user_copy_scope_end(&s)==NUS_X86_64_USER_COPY_FIXUP_OK);
 assert(nus_x86_64_user_copy_scope_end(&s)==NUS_X86_64_USER_COPY_FIXUP_INVALID_ARGUMENT);
 assert(nus_x86_64_user_copy_scope_begin(&s,UINT64_C(0xffff800000001000),UINT64_C(0xffff800000001100),0x400000u,16u,NUS_X86_64_USER_COPY_WRITE)==NUS_X86_64_USER_COPY_FIXUP_OK);
 assert(nus_x86_64_user_copy_page_fault(&s,UINT64_C(0xffff800000001000),0x400008u,1u<<1,0x08u,&resume)==NUS_X86_64_USER_COPY_FIXUP_OK);
 assert(nus_x86_64_user_copy_scope_end(&s)==NUS_X86_64_USER_COPY_FIXUP_OK);
 return 0;
}
