/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_SYSCALL_DISPATCHER_H
#define NUSANTARA_X86_64_NATIVE_SYSCALL_DISPATCHER_H
#include <stdint.h>
#include "native-syscall-process-context.h"
#include "native-paged-user-copy.h"
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_SYSCALL_PROCESS_EXIT 1u
#define NUS_X86_64_SYSCALL_PROCESS_ID 2u
#define NUS_X86_64_SYSCALL_CONSOLE_WRITE 6u
#define NUS_X86_64_SYSCALL_CONSOLE_CHUNK 128u
#define NUS_X86_64_SYSCALL_CONSOLE_MAX 4096u
typedef enum nus_x86_64_syscall_dispatch_status {
 NUS_X86_64_SYSCALL_DISPATCH_OK=0,
 NUS_X86_64_SYSCALL_DISPATCH_INVALID_ARGUMENT,
 NUS_X86_64_SYSCALL_DISPATCH_CONTEXT_FAILURE,
 NUS_X86_64_SYSCALL_DISPATCH_COPY_FAILURE,
 NUS_X86_64_SYSCALL_DISPATCH_PLATFORM_FAILURE,
 NUS_X86_64_SYSCALL_DISPATCH_EXIT_HANDOFF_RETURNED
} nus_x86_64_syscall_dispatch_status;
typedef struct nus_x86_64_syscall_platform_ops {
 void *context;
 int (*console_write)(void *,const char *,uint32_t);
 int (*request_process_exit)(void *,uint64_t,int32_t);
} nus_x86_64_syscall_platform_ops;
typedef struct nus_x86_64_syscall_result {
 nus_x86_64_syscall_dispatch_status status;
 int64_t value;
} nus_x86_64_syscall_result;
/* RAX=number, RDI=arg1, RSI=arg2. Caller serializes process and address-space lifetime. */
nus_x86_64_syscall_result nus_x86_64_dispatch_syscall(
 const nusantara_os_process_manager_t *,const nusantara_os_scheduler_t *,
 const nusantara_os_task_t *,const nus_x86_64_paged_user_copy_ops *,
 const nus_x86_64_syscall_platform_ops *,uint64_t,uint64_t,uint64_t);
#ifdef __cplusplus
}
#endif
#endif
