/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_USER_SYSCALL_H
#define NUSANTARA_ARM64_USER_SYSCALL_H
#include <stddef.h>
#include <stdint.h>
#include "exception.h"
#define NUSANTARA_ARM64_SVC_IMMEDIATE 0u
#define NUSANTARA_ARM64_SYSCALL_WRITE 1u
#define NUSANTARA_ARM64_SYSCALL_EXIT  2u
#define NUSANTARA_ARM64_SYSCALL_YIELD 3u
#define NUSANTARA_ARM64_SYSCALL_GETPID 4u
#define NUSANTARA_ARM64_SYSCALL_ENOSYS (-38)
#define NUSANTARA_ARM64_SYSCALL_EFAULT (-14)
#define NUSANTARA_ARM64_SYSCALL_EINVAL (-22)
typedef struct nusantara_arm64_user_syscall_ops {
 void *context;
 int (*validate_user_range)(void *context,uintptr_t address,size_t length);
 int64_t (*write)(void *context,uintptr_t address,size_t length);
 int64_t (*exit)(void *context,int status);
 int64_t (*yield)(void *context);
 /* Optional scheduler-aware callbacks: return the frame to restore with ERET. */
 nusantara_arm64_exception_frame_t *(*exit_frame)(
     void *context,nusantara_arm64_exception_frame_t *current,int status);
 nusantara_arm64_exception_frame_t *(*yield_frame)(
     void *context,nusantara_arm64_exception_frame_t *current);
 /* Trusted PID provider; it never accepts a PID from user registers. */
 int64_t (*getpid)(void *context);
} nusantara_arm64_user_syscall_ops_t;

/* Caller-owned immutable-after-prepare service context. Zero-initialize the
 * service before use, prepare it exactly once from a serialized setup path while dispatch is quiescent, and
 * keep it alive until no CPU can dispatch through it. Use one service per CPU
 * or process domain according to the scheduler/address-space ownership model. */
typedef struct nusantara_arm64_user_syscall_service {
 nusantara_arm64_user_syscall_ops_t ops;
 uint8_t initialized;
} nusantara_arm64_user_syscall_service_t;

/* Prepare an independent one-shot syscall service without changing global dispatch. */
int nusantara_arm64_user_syscall_service_prepare(
 nusantara_arm64_user_syscall_service_t *service,
 const nusantara_arm64_user_syscall_ops_t *ops);
nusantara_arm64_exception_frame_t *nusantara_arm64_user_syscall_service_handle(
 void *context,nusantara_arm64_exception_frame_t *frame);
/* One-shot compatibility publication: first valid call wins; concurrent or later
 * attempts are rejected. The operations and callback context remain immutable
 * and must outlive all dispatches. Publish during serialized primary-CPU boot.
 * This does not install or replace the exception dispatcher. */
int nusantara_arm64_user_syscall_prepare(const nusantara_arm64_user_syscall_ops_t *ops);
/* Stable context pointer for router registration after successful prepare(). */
void *nusantara_arm64_user_syscall_context(void);
/* Compatibility helper that also installs the syscall handler globally. */
int nusantara_arm64_user_syscall_init(const nusantara_arm64_user_syscall_ops_t *ops);
nusantara_arm64_exception_frame_t *nusantara_arm64_user_syscall_handle_exception(
 void *context,nusantara_arm64_exception_frame_t *frame);
void nusantara_arm64_enter_user(uintptr_t entry,uintptr_t stack_top,uintptr_t argument)
 __attribute__((noreturn));
#endif
