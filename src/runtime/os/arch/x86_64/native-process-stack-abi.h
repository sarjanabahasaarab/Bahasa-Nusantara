/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_PROCESS_STACK_ABI_H
#define NUSANTARA_X86_64_PROCESS_STACK_ABI_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_SYSV_AT_NULL UINT64_C(0)
#define NUS_X86_64_PROCESS_STACK_ABI_WORDS 5u
#define NUS_X86_64_PROCESS_STACK_ABI_BYTES 40u
typedef int (*nus_x86_64_process_stack_write_fn)(void *,uint64_t,const void *,uint64_t);
typedef enum nus_x86_64_process_stack_abi_status {
 NUS_X86_64_PROCESS_STACK_ABI_OK=0,
 NUS_X86_64_PROCESS_STACK_ABI_INVALID_ARGUMENT=-1,
 NUS_X86_64_PROCESS_STACK_ABI_INVALID_RANGE=-2,
 NUS_X86_64_PROCESS_STACK_ABI_WRITE_FAILURE=-3
} nus_x86_64_process_stack_abi_status;
typedef struct nus_x86_64_process_stack_abi {
 uint64_t stack_pointer,stack_top,argc,argv,envp,auxv;
 uint8_t ready;
} nus_x86_64_process_stack_abi;
/* Builds a minimal no-argument/no-environment System V AMD64 process stack.
 * The callback safely copies into the target address space; it must never
 * dereference a user virtual address as a kernel pointer. */
nus_x86_64_process_stack_abi_status nus_x86_64_process_stack_abi_build(
 uint64_t stack_base,uint64_t stack_top,
 nus_x86_64_process_stack_write_fn write_user,void *context,
 nus_x86_64_process_stack_abi *out);
#ifdef __cplusplus
}
#endif
#endif
