/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_CONTEXT_SWITCH_H
#define NUSANTARA_X86_64_NATIVE_CONTEXT_SWITCH_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Cooperative kernel-thread context; rsp points at the suspended return address. */
typedef struct nus_x86_64_kernel_context {
 uint64_t rsp,rbx,rbp,r12,r13,r14,r15;
} nus_x86_64_kernel_context;
void nus_x86_64_context_switch(nus_x86_64_kernel_context *from,
 const nus_x86_64_kernel_context *to);
#ifdef __cplusplus
}
#endif
#endif
