/* SPDX-License-Identifier: Apache-2.0 */
#include "native-syscall-dispatcher.h"
#include <stddef.h>
#include <stdint.h>
#define NUS_ENOSYS 38
#define NUS_EFAULT 14
#define NUS_EINVAL 22
#define NUS_EIO 5
static nus_x86_64_syscall_result make_result(nus_x86_64_syscall_dispatch_status s,int64_t v) {
 nus_x86_64_syscall_result r;r.status=s;r.value=v;return r;
}
nus_x86_64_syscall_result nus_x86_64_dispatch_syscall(
 const nusantara_os_process_manager_t *manager,const nusantara_os_scheduler_t *scheduler,
 const nusantara_os_task_t *task,const nus_x86_64_paged_user_copy_ops *copy_ops,
 const nus_x86_64_syscall_platform_ops *platform,uint64_t number,uint64_t arg1,uint64_t arg2) {
 nus_x86_64_syscall_process_context process;
 nus_x86_64_syscall_context_status cs;
 if(!manager||!scheduler||!task)
  return make_result(NUS_X86_64_SYSCALL_DISPATCH_INVALID_ARGUMENT,-NUS_EINVAL);
 cs=nus_x86_64_resolve_syscall_process_context(manager,scheduler,task,&process);
 if(cs!=NUS_X86_64_SYSCALL_CONTEXT_OK)
  return make_result(NUS_X86_64_SYSCALL_DISPATCH_CONTEXT_FAILURE,-NUS_EFAULT);
 switch(number) {
 case NUS_X86_64_SYSCALL_PROCESS_ID:
  return make_result(NUS_X86_64_SYSCALL_DISPATCH_OK,(int64_t)process.process_id);
 case NUS_X86_64_SYSCALL_CONSOLE_WRITE: {
  nus_x86_64_paged_user_copy_ops scoped;
  char buffer[NUS_X86_64_SYSCALL_CONSOLE_CHUNK];
  uint64_t copied=0u;
  if(!copy_ops||!platform||!platform->console_write||
     (arg2!=0u&&arg1==0u)||arg2>NUS_X86_64_SYSCALL_CONSOLE_MAX)
   return make_result(NUS_X86_64_SYSCALL_DISPATCH_INVALID_ARGUMENT,-NUS_EINVAL);
  if(arg2==0u)return make_result(NUS_X86_64_SYSCALL_DISPATCH_OK,0);
  if(arg1>UINT64_MAX-arg2)
   return make_result(NUS_X86_64_SYSCALL_DISPATCH_INVALID_ARGUMENT,-NUS_EFAULT);
  scoped=*copy_ops;scoped.pml4_physical=process.pml4_physical;
  while(copied<arg2) {
   uint64_t left=arg2-copied;
   uint32_t chunk=left>NUS_X86_64_SYSCALL_CONSOLE_CHUNK?
    NUS_X86_64_SYSCALL_CONSOLE_CHUNK:(uint32_t)left;
   nus_x86_64_user_memory_status copy_status=nus_x86_64_copy_from_user_paged(
    &scoped,buffer,arg1+copied,(size_t)chunk);
   if(copy_status!=NUS_X86_64_USER_MEMORY_OK)
    return make_result(NUS_X86_64_SYSCALL_DISPATCH_COPY_FAILURE,
     copied?(int64_t)copied:-NUS_EFAULT);
   if(platform->console_write(platform->context,buffer,chunk)!=0)
    return make_result(NUS_X86_64_SYSCALL_DISPATCH_PLATFORM_FAILURE,
     copied?(int64_t)copied:-NUS_EIO);
   copied+=chunk;
  }
  return make_result(NUS_X86_64_SYSCALL_DISPATCH_OK,(int64_t)copied);
 }
 case NUS_X86_64_SYSCALL_PROCESS_EXIT:
  if(!platform||!platform->request_process_exit||arg1>(uint64_t)INT32_MAX)
   return make_result(NUS_X86_64_SYSCALL_DISPATCH_INVALID_ARGUMENT,-NUS_EINVAL);
  if(platform->request_process_exit(platform->context,process.process_id,(int32_t)arg1)!=0)
   return make_result(NUS_X86_64_SYSCALL_DISPATCH_PLATFORM_FAILURE,-NUS_EIO);
  /* Returning from a successful exit callback violates the non-returning
   * handoff contract. Never publish a normal syscall return frame for it.
   */
  return make_result(NUS_X86_64_SYSCALL_DISPATCH_EXIT_HANDOFF_RETURNED,-NUS_EIO);
 default:
  return make_result(NUS_X86_64_SYSCALL_DISPATCH_OK,-NUS_ENOSYS);
 }
}
