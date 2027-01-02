/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_EXCEPTION_DISPATCHER_H
#define NUSANTARA_X86_64_NATIVE_EXCEPTION_DISPATCHER_H
#include <stdint.h>
#include "native-isr-stubs.h"
#include "native-gdt-tss.h"
#include "native-user-copy-fixup.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_exception_disposition {
 NUS_X86_64_EXCEPTION_HANDLED=0, NUS_X86_64_EXCEPTION_PROCESS_TERMINATED=1,
 NUS_X86_64_EXCEPTION_KERNEL_FATAL=2, NUS_X86_64_EXCEPTION_INVALID_FRAME=3
} nus_x86_64_exception_disposition;
typedef struct nus_x86_64_exception_dispatch_ops {
 void *context;
 int (*handle_user_exception)(void *,const nus_x86_64_exception_frame *,uint64_t);
 void (*handle_kernel_exception)(void *,const nus_x86_64_exception_frame *,uint64_t);
 uint64_t (*read_cr2)(void *);
 nus_x86_64_user_copy_fault_scope *user_copy_scope;
} nus_x86_64_exception_dispatch_ops;
typedef struct nus_x86_64_exception_dispatcher {
 const nus_x86_64_exception_dispatch_ops *ops;
 uint32_t initialized,dispatch_count,user_fault_count,kernel_fault_count,rejected_count;
} nus_x86_64_exception_dispatcher;
int nus_x86_64_exception_dispatcher_init(nus_x86_64_exception_dispatcher *,const nus_x86_64_exception_dispatch_ops *);
nus_x86_64_exception_disposition nus_x86_64_exception_dispatch_frame(nus_x86_64_exception_dispatcher *,nus_x86_64_exception_frame *);
#ifdef __cplusplus
}
#endif
#endif
