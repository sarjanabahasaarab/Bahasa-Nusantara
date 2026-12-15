/* SPDX-License-Identifier: Apache-2.0 */
#include "user-syscall.h"
#include <limits.h>
#include <stdatomic.h>

static nusantara_arm64_user_syscall_ops_t active_ops;
/* One-shot compatibility publication: 0=empty, 1=writer, 2=ready. */
static atomic_uint active_state = ATOMIC_VAR_INIT(0u);

static int valid_ops(const nusantara_arm64_user_syscall_ops_t *ops)
{
 return ops && ops->validate_user_range && ops->write &&
        (ops->exit || ops->exit_frame) && (ops->yield || ops->yield_frame);
}

int nusantara_arm64_user_syscall_service_prepare(
 nusantara_arm64_user_syscall_service_t *service,
 const nusantara_arm64_user_syscall_ops_t *ops)
{
 /* Service storage is zero-initialized before publication and prepared once. */
 if (!service || service->initialized != 0u || !valid_ops(ops)) return 0;
 service->ops = *ops;
 service->initialized = 1u;
 return 1;
}

int nusantara_arm64_user_syscall_prepare(const nusantara_arm64_user_syscall_ops_t *ops)
{
 unsigned int expected = 0u;
 if (!valid_ops(ops)) return 0;
 if (!atomic_compare_exchange_strong_explicit(
         &active_state, &expected, 1u,
         memory_order_acq_rel, memory_order_acquire))
  return 0;
 active_ops = *ops;
 atomic_store_explicit(&active_state, 2u, memory_order_release);
 return 1;
}

void *nusantara_arm64_user_syscall_context(void)
{
 return atomic_load_explicit(&active_state, memory_order_acquire) == 2u
        ? (void *)&active_ops : 0;
}

int nusantara_arm64_user_syscall_init(const nusantara_arm64_user_syscall_ops_t *ops)
{
 if (!nusantara_arm64_user_syscall_prepare(ops)) return 0;
 return nusantara_arm64_exception_set_handler(
     nusantara_arm64_user_syscall_handle_exception, &active_ops);
}

static nusantara_arm64_exception_frame_t *dispatch_syscall(
 const nusantara_arm64_user_syscall_ops_t *ops,
 nusantara_arm64_exception_frame_t *frame)
{
 uint32_t ec, imm;
 uint64_t number;
 int64_t result;
 if (!ops || !frame || (((uintptr_t)frame & 0x0fu) != 0u) ||
     frame->vector != 8u) return 0;
 ec = (uint32_t)((frame->esr_el1 >> 26) & 0x3fu);
 imm = (uint32_t)(frame->esr_el1 & 0xffffu);
 if (ec != 0x15u || imm != NUSANTARA_ARM64_SVC_IMMEDIATE) return 0;
 number = frame->x[8];
 switch (number) {
 case NUSANTARA_ARM64_SYSCALL_WRITE:
#if SIZE_MAX < UINT64_MAX
  if (frame->x[1] > (uint64_t)SIZE_MAX) {
   result = NUSANTARA_ARM64_SYSCALL_EFAULT;
   break;
  }
#endif
  if (!ops->validate_user_range(ops->context,
          (uintptr_t)frame->x[0], (size_t)frame->x[1]))
   result = NUSANTARA_ARM64_SYSCALL_EFAULT;
  else
   result = ops->write(ops->context,
       (uintptr_t)frame->x[0], (size_t)frame->x[1]);
  break;
 case NUSANTARA_ARM64_SYSCALL_GETPID:
  result = ops->getpid ? ops->getpid(ops->context) :
           NUSANTARA_ARM64_SYSCALL_ENOSYS;
  break;
 case NUSANTARA_ARM64_SYSCALL_EXIT:
  if (frame->x[0] > (uint64_t)INT_MAX &&
      frame->x[0] < (uint64_t)(int64_t)INT_MIN) {
   result = NUSANTARA_ARM64_SYSCALL_EINVAL;
   break;
  }
  if (ops->exit_frame)
   return ops->exit_frame(ops->context, frame, (int)(int64_t)frame->x[0]);
  result = ops->exit(ops->context, (int)(int64_t)frame->x[0]);
  break;
 case NUSANTARA_ARM64_SYSCALL_YIELD:
  if (ops->yield_frame)
   return ops->yield_frame(ops->context, frame);
  result = ops->yield(ops->context);
  break;
 default:
  result = NUSANTARA_ARM64_SYSCALL_ENOSYS;
  break;
 }
 frame->x[0] = (uint64_t)result;
 return frame;
}

nusantara_arm64_exception_frame_t *nusantara_arm64_user_syscall_service_handle(
 void *context, nusantara_arm64_exception_frame_t *frame)
{
 nusantara_arm64_user_syscall_service_t *service =
     (nusantara_arm64_user_syscall_service_t *)context;
 if (!service || service->initialized == 0u) return 0;
 return dispatch_syscall(&service->ops, frame);
}

nusantara_arm64_exception_frame_t *nusantara_arm64_user_syscall_handle_exception(
 void *context, nusantara_arm64_exception_frame_t *frame)
{
 nusantara_arm64_user_syscall_ops_t *ops =
     (nusantara_arm64_user_syscall_ops_t *)context;
 if (atomic_load_explicit(&active_state, memory_order_acquire) != 2u ||
     ops != &active_ops) return 0;
 return dispatch_syscall(ops, frame);
}
