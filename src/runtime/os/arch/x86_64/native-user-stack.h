/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_USER_STACK_H
#define NUSANTARA_X86_64_NATIVE_USER_STACK_H
#include <stddef.h>
#include <stdint.h>
#include "../../memory/physical-frame-allocator.h"
#include "x86-page-table.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef int (*nus_x86_64_user_stack_zero_frame_fn)(void *context,uint64_t physical);
typedef struct nus_x86_64_native_user_stack {
 nusantara_os_physical_frame_allocator_t *pmm;
 const nus_x86_64_page_table_ops *page_table;
 nus_x86_64_user_stack_zero_frame_fn zero_frame;
 void *zero_context;
 uint64_t pml4_physical, stack_base, stack_top;
 uint64_t *frames;
 uint8_t *mapped;
 size_t capacity, page_count;
 uint8_t physical_address_bits, initialized, active;
} nus_x86_64_native_user_stack;
int nus_x86_64_native_user_stack_init(nus_x86_64_native_user_stack *,
 nusantara_os_physical_frame_allocator_t *,const nus_x86_64_page_table_ops *,
 uint64_t,uint8_t,nus_x86_64_user_stack_zero_frame_fn,void *,
 uint64_t *,uint8_t *,size_t);
/* Maps [base, base + pages*4096); one unmapped guard page is reserved below
 * and one above. The stack is user RW/NX, and top is 16-byte aligned. */
int nus_x86_64_native_user_stack_create(nus_x86_64_native_user_stack *,
 uint64_t,size_t);
int nus_x86_64_native_user_stack_destroy(nus_x86_64_native_user_stack *);
#ifdef __cplusplus
}
#endif
#endif
