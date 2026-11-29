/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_long_run_round_robin_stability(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 uint64_t ids[4];
 size_t i;
 uint64_t low,high;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_aging_interval(&s,UINT64_MAX)==NUSANTARA_OS_SCHEDULER_OK);
 for(i=0u;i<4u;++i)
  assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x41000u+(uintptr_t)(i*16u),NULL,1u,&ids[i])==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
 for(i=0u;i<10000u;++i)
  assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next!=NULL);
 low=UINT64_MAX;high=0u;
 for(i=0u;i<4u;++i) {
  const nusantara_os_task_t *t=nusantara_os_scheduler_find(&s,ids[i]);
  assert(t&&(t->state==NUSANTARA_OS_TASK_READY||t->state==NUSANTARA_OS_TASK_RUNNING));
  if(t->dispatches<low)low=t->dispatches;
  if(t->dispatches>high)high=t->dispatches;
 }
 assert(high-low<=1u);
 assert(s.total_ticks==10000u);
 assert(s.context_switches==10000u);
 assert(s.total_preemptions==0u);
}

static void test_no_runnable_task_and_recovery(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=(nusantara_os_task_t *)(uintptr_t)1u;
 uint64_t a,b;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x51000u,NULL,1u,&a)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x52000u,NULL,1u,&b)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==a);
 assert(nusantara_os_scheduler_block(&s,a)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_block(&s,b)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_NO_RUNNABLE_TASK);
 assert(next==NULL);
 assert(nusantara_os_scheduler_unblock(&s,b)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==b);
 assert(nusantara_os_scheduler_unblock(&s,a)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
 assert(next&&next->id==a);
}

static void test_accounting_counters_saturate_without_wrapping(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 const nusantara_os_task_t *ready;
 uint64_t a,b;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_aging_interval(&s,UINT64_MAX)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x61000u,NULL,1u,&a)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x62000u,NULL,1u,&b)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==a);
 s.total_ticks=UINT64_MAX;
 s.context_switches=UINT64_MAX;
 s.total_preemptions=UINT64_MAX;
 s.tasks[s.current].cpu_ticks=UINT64_MAX;
 s.tasks[s.current].preemptions=UINT64_MAX;
 ready=(const nusantara_os_task_t *)nusantara_os_scheduler_find(&s,b);
 assert(ready!=NULL);
 s.tasks[1].ready_wait_ticks=UINT64_MAX;
 s.tasks[1].max_ready_wait_ticks=UINT64_MAX;
 s.tasks[1].ready_wait_events=UINT64_MAX;
 s.tasks[1].dispatches=UINT64_MAX;
 s.tasks[1].max_dispatch_latency_ticks=UINT64_MAX;
 s.tasks[1].dispatch_deadline_ticks=1u;
 s.tasks[1].deadline_misses=UINT64_MAX;
 assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==b);
 assert(s.total_ticks==UINT64_MAX);
 assert(s.context_switches==UINT64_MAX);
 assert(s.total_preemptions==UINT64_MAX);
 assert(s.tasks[0].cpu_ticks==UINT64_MAX);
 assert(s.tasks[0].preemptions==UINT64_MAX);
 assert(s.tasks[1].ready_wait_ticks==0u);
 assert(s.tasks[1].max_ready_wait_ticks==UINT64_MAX);
 assert(s.tasks[1].ready_wait_events==UINT64_MAX);
 assert(s.tasks[1].dispatches==UINT64_MAX);
 assert(s.tasks[1].max_dispatch_latency_ticks==UINT64_MAX);
 assert(s.tasks[1].deadline_misses==UINT64_MAX);
}

int main(void) {
 test_long_run_round_robin_stability();
 test_no_runnable_task_and_recovery();
 test_accounting_counters_saturate_without_wrapping();
 puts("Phase 136: scheduler long-run stability tests passed");
 return 0;
}
