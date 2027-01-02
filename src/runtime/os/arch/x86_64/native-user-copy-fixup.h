/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_USER_COPY_FIXUP_H
#define NUSANTARA_X86_64_NATIVE_USER_COPY_FIXUP_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_user_copy_direction {
 NUS_X86_64_USER_COPY_READ=0,
 NUS_X86_64_USER_COPY_WRITE=1
} nus_x86_64_user_copy_direction;
typedef enum nus_x86_64_user_copy_fixup_status {
 NUS_X86_64_USER_COPY_FIXUP_OK=0,
 NUS_X86_64_USER_COPY_FIXUP_INVALID_ARGUMENT,
 NUS_X86_64_USER_COPY_FIXUP_BUSY,
 NUS_X86_64_USER_COPY_FIXUP_NOT_HANDLED
} nus_x86_64_user_copy_fixup_status;
/* Per-CPU state: caller must disable migration/preemption while active. */
typedef struct nus_x86_64_user_copy_fault_scope {
 uint64_t fault_ip;
 uint64_t fixup_ip;
 uint64_t user_start;
 uint64_t user_end;
 uint32_t active;
 uint32_t direction;
 uint32_t magic;
} nus_x86_64_user_copy_fault_scope;
void nus_x86_64_user_copy_scope_init(nus_x86_64_user_copy_fault_scope *);
/* Begin one bounded copy scope. end is exclusive and must be lower-half user. */
nus_x86_64_user_copy_fixup_status nus_x86_64_user_copy_scope_begin(
 nus_x86_64_user_copy_fault_scope *,uint64_t fault_ip,uint64_t fixup_ip,
 uint64_t user_start,uint64_t length,nus_x86_64_user_copy_direction);
/* Resolve only a matching supervisor data fault at the registered instruction. */
nus_x86_64_user_copy_fixup_status nus_x86_64_user_copy_page_fault(
 nus_x86_64_user_copy_fault_scope *,uint64_t fault_ip,uint64_t fault_address,
 uint64_t error_code,uint16_t saved_cs,uint64_t *resume_ip);
/* End after copy success or after applying the returned fixup. */
nus_x86_64_user_copy_fixup_status nus_x86_64_user_copy_scope_end(
 nus_x86_64_user_copy_fault_scope *);
#ifdef __cplusplus
}
#endif
#endif
