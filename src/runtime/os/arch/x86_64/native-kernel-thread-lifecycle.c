/* SPDX-License-Identifier: Apache-2.0 */
#include "native-kernel-thread-lifecycle.h"
nus_x86_64_thread_lifecycle_status nus_x86_64_kernel_thread_terminate(
 nusantara_os_scheduler_t *scheduler,uint64_t task_id) {
 nusantara_os_scheduler_status_t status;
 if(!scheduler||task_id==0u)return NUS_X86_64_THREAD_LIFECYCLE_INVALID_ARGUMENT;
 status=nusantara_os_scheduler_terminate(scheduler,task_id);
 if(status!=NUSANTARA_OS_SCHEDULER_OK)
  return NUS_X86_64_THREAD_LIFECYCLE_SCHEDULER_FAILURE;
 return NUS_X86_64_THREAD_LIFECYCLE_OK;
}
nus_x86_64_thread_lifecycle_status nus_x86_64_kernel_thread_reap(
 nusantara_os_scheduler_t *scheduler,uint64_t task_id,void *expected_context,
 void *stack_base,nus_x86_64_thread_release_fn release_resources,
 void *release_context) {
 const nusantara_os_task_t *task;
 nusantara_os_scheduler_status_t status;
 if(!scheduler||task_id==0u||!expected_context||!stack_base||!release_resources)
  return NUS_X86_64_THREAD_LIFECYCLE_INVALID_ARGUMENT;
 task=nusantara_os_scheduler_find(scheduler,task_id);
 if(!task)return NUS_X86_64_THREAD_LIFECYCLE_SCHEDULER_FAILURE;
 if(task->state!=NUSANTARA_OS_TASK_TERMINATED)
  return NUS_X86_64_THREAD_LIFECYCLE_NOT_TERMINATED;
 if(task->architecture_context!=expected_context)
  return NUS_X86_64_THREAD_LIFECYCLE_INVALID_ARGUMENT;
 if(!task->switch_acknowledged)
  return NUS_X86_64_THREAD_LIFECYCLE_SWITCH_NOT_ACKNOWLEDGED;
 if(scheduler->has_current&&scheduler->current<NUSANTARA_OS_SCHEDULER_MAX_TASKS&&
    &scheduler->tasks[scheduler->current]==task)
  return NUS_X86_64_THREAD_LIFECYCLE_STILL_CURRENT;
 /* Keep the scheduler tombstone until resource cleanup succeeds, so failures
  * can be retried without making the task runnable or losing its identity.
  */
 if(release_resources(expected_context,stack_base,release_context)!=0)
  return NUS_X86_64_THREAD_LIFECYCLE_RELEASE_FAILED;
 status=nusantara_os_scheduler_release_terminated(scheduler,task_id);
 if(status!=NUSANTARA_OS_SCHEDULER_OK)
  return NUS_X86_64_THREAD_LIFECYCLE_SCHEDULER_FAILURE;
 return NUS_X86_64_THREAD_LIFECYCLE_OK;
}
