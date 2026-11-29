/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_maximum_task_load_and_round_robin_fairness(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 uint64_t ids[NUSANTARA_OS_SCHEDULER_MAX_TASKS];
 uint64_t extra=0u;
 size_t i;
 uint64_t dispatch_total=0u;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_aging_interval(&s,UINT64_MAX)==NUSANTARA_OS_SCHEDULER_OK);
 for(i=0u;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i) {
  uintptr_t sp=(uintptr_t)0x10000u+(uintptr_t)(i*16u);
  assert(nusantara_os_scheduler_add(&s,sp,NULL,1u,&ids[i])==NUSANTARA_OS_SCHEDULER_OK);
  assert(nusantara_os_scheduler_set_priority(&s,ids[i],7u)==NUSANTARA_OS_SCHEDULER_OK);
 }
 assert(s.count==NUSANTARA_OS_SCHEDULER_MAX_TASKS);
 assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x20000u,NULL,1u,&extra)==NUSANTARA_OS_SCHEDULER_FULL);
 assert(s.count==NUSANTARA_OS_SCHEDULER_MAX_TASKS);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
 assert(next&&next->id==ids[0]);
 for(i=0u;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i) {
  assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
  assert(next&&next->id==ids[(i+1u)%NUSANTARA_OS_SCHEDULER_MAX_TASKS]);
 }
 for(i=0u;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i) {
  const nusantara_os_task_t *task=nusantara_os_scheduler_find(&s,ids[i]);
  assert(task&&task->dispatches>=1u);
  dispatch_total+=task->dispatches;
 }
 assert(dispatch_total==NUSANTARA_OS_SCHEDULER_MAX_TASKS+1u);
 assert(s.total_ticks==NUSANTARA_OS_SCHEDULER_MAX_TASKS);
 assert(s.context_switches==NUSANTARA_OS_SCHEDULER_MAX_TASKS);
 assert(s.total_preemptions==0u);
}

static void test_terminated_tasks_are_never_dispatched(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 uint64_t ids[NUSANTARA_OS_SCHEDULER_MAX_TASKS];
 size_t i;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_aging_interval(&s,UINT64_MAX)==NUSANTARA_OS_SCHEDULER_OK);
 for(i=0u;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i)
  assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x30000u+(uintptr_t)(i*16u),NULL,1u,&ids[i])==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==ids[0]);
 assert(nusantara_os_scheduler_terminate(&s,ids[17])==NUSANTARA_OS_SCHEDULER_OK);
 assert(s.count==NUSANTARA_OS_SCHEDULER_MAX_TASKS-1u);
 for(i=0u;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS-1u;++i) {
  assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
  assert(next&&next->id!=ids[17]);
 }
 assert(nusantara_os_scheduler_find(&s,ids[17])!=NULL);
 assert(nusantara_os_scheduler_find(&s,ids[17])->state==NUSANTARA_OS_TASK_TERMINATED);
}

int main(void) {
 test_maximum_task_load_and_round_robin_fairness();
 test_terminated_tasks_are_never_dispatched();
 puts("Phase 135: scheduler load and fairness stress tests passed");
 return 0;
}
