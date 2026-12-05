/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_starvation_eventually_preempts(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 const nusantara_os_task_t *low;
 uint64_t low_id=0u,high_id=0u;
 unsigned i;
 nusantara_os_scheduler_init(&s);
 assert(s.aging_interval_ticks==NUSANTARA_OS_SCHEDULER_DEFAULT_AGING_INTERVAL);
 assert(nusantara_os_scheduler_set_aging_interval(&s,2u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_aging_interval(&s,0u)==NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT);
 assert(nusantara_os_scheduler_add(&s,0x1000u,NULL,100u,&low_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x2000u,NULL,100u,&high_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,low_id,1u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,high_id,10u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==high_id);
 for(i=0u;i<20u;++i)assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
 assert(next->id==low_id);
 low=nusantara_os_scheduler_find(&s,low_id);
 assert(low&&low->ready_wait_ticks==0u&&low->max_ready_wait_ticks==20u);
 assert(low->ready_wait_events==1u);
}

static void test_priority_inheritance_remains_authoritative(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 uint64_t low_id=0u,owner_id=0u;
 unsigned i;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_aging_interval(&s,2u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x3000u,NULL,100u,&low_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x4000u,NULL,100u,&owner_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,low_id,1u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,owner_id,10u)==NUSANTARA_OS_SCHEDULER_OK);
 /* Simulate a mutex owner boosted by priority inheritance. */
 assert(nusantara_os_scheduler_set_effective_priority(&s,owner_id,12u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==owner_id);
 for(i=0u;i<22u;++i) {
  assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
  assert(next->id==owner_id);
 }
 assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
 assert(next->id==owner_id);
 assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
 assert(next->id==low_id);
}

static void test_aging_score_saturates(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 uint64_t low_id=0u,high_id=0u;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_aging_interval(&s,1u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x5000u,NULL,100u,&low_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x6000u,NULL,100u,&high_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,low_id,UINT32_MAX)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,high_id,0u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==low_id);
 /* The READY task's wait counter is allowed to saturate without score overflow. */
 s.tasks[1].ready_wait_ticks=UINT64_MAX;
 assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK);
 assert(next->id==high_id);
}

int main(void) {
 test_starvation_eventually_preempts();
 test_priority_inheritance_remains_authoritative();
 test_aging_score_saturates();
 puts("Phase 133: priority aging contract tests passed");
 return 0;
}
