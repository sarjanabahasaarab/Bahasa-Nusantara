/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_USER_ENTRY_H
#define NUSANTARA_X86_64_NATIVE_USER_ENTRY_H
#include <stdint.h>
#include "native-process-image.h"
#include "native-process-stack-abi.h"
#include "native-gdt-tss.h"
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_USER_INITIAL_RFLAGS UINT64_C(0x202)
typedef struct nus_x86_64_user_iret_frame {
 uint64_t rip,cs,rflags,rsp,ss;
} nus_x86_64_user_iret_frame;
typedef int (*nus_x86_64_user_slot_write_fn)(void *,uint64_t,uint64_t);
typedef struct nus_x86_64_user_entry_context {
 nus_x86_64_user_iret_frame iret;
 uint64_t initial_return_slot;
 uint64_t initial_return_value;
 uint8_t ready_for_iret;
 uint8_t sysv_process_stack;
} nus_x86_64_user_entry_context;
int nus_x86_64_user_entry_prepare(const nus_x86_64_native_process_image *,
 nus_x86_64_user_entry_context *);
int nus_x86_64_user_entry_prepare_sysv(const nus_x86_64_native_process_image *,
 const nus_x86_64_process_stack_abi *,nus_x86_64_user_entry_context *);
int nus_x86_64_user_entry_seed_return(nus_x86_64_user_entry_context *,
 nus_x86_64_user_slot_write_fn,void *);
#ifdef __cplusplus
}
#endif
#endif
