/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_ISR_STUBS_H
#define NUSANTARA_X86_64_NATIVE_ISR_STUBS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

#define NUS_X86_64_EXCEPTION_VECTOR_COUNT 32u
#define NUS_X86_64_EXCEPTION_ERROR_CODE_MASK \
    ((UINT32_C(1) << 8) | (UINT32_C(1) << 10) | (UINT32_C(1) << 11) | \
     (UINT32_C(1) << 12) | (UINT32_C(1) << 13) | (UINT32_C(1) << 14) | \
     (UINT32_C(1) << 17) | (UINT32_C(1) << 21) | (UINT32_C(1) << 29) | \
     (UINT32_C(1) << 30))

/*
 * Layout at the dispatcher entry (lowest address first).
 * rsp/ss are present only when the CPU crossed privilege levels.
 */
typedef struct nus_x86_64_exception_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    uint64_t vector, error_code;
    uint64_t rip, cs, rflags;
    uint64_t rsp, ss;
} nus_x86_64_exception_frame;

extern void (*const nus_x86_64_exception_stub_table[
    NUS_X86_64_EXCEPTION_VECTOR_COUNT])(void);

/* Platform supplies this function; it runs on the kernel exception stack. */
void nus_x86_64_exception_dispatch(nus_x86_64_exception_frame *frame);

#ifdef __cplusplus
}
#endif
#endif
