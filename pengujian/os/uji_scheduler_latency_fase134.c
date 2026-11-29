/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static void test_dispatch_latency_and_deadline_boundary(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 const nusantara_os_task_t *low;
 uint64_t high_id=0u,low_id=0u;
 unsigned i;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_aging_interval(&s,1u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x1000u,NULL,2u,&high_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x2000u,NULL,2u,&low_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,high_id,10u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,low_id,1u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_dispatch_deadline(&s,low_id,10u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==high_id);
 for(i=0u;i<9u;++i)assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==high_id);
 assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==low_id);
 low=nusantara_os_scheduler_find(&s,low_id);
 assert(low&&low->last_dispatch_latency_ticks==10u);
 assert(low->max_dispatch_latency_ticks==10u&&low->deadline_misses==0u);
}

static void test_unblock_starts_a_new_deadline_window(void) {
 nusantara_os_scheduler_t s;
 nusantara_os_task_t *next=NULL;
 const nusantara_os_task_t *low;
 uint64_t high_id=0u,low_id=0u;
 unsigned i;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_aging_interval(&s,1u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x3000u,NULL,2u,&high_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,0x4000u,NULL,2u,&low_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,high_id,10u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_priority(&s,low_id,1u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_schedule(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==high_id);
 assert(nusantara_os_scheduler_block(&s,low_id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==high_id);
 assert(nusantara_os_scheduler_set_dispatch_deadline(&s,low_id,1u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_unblock(&s,low_id)==NUSANTARA_OS_SCHEDULER_OK);
 for(i=0u;i<9u;++i)assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==high_id);
 assert(nusantara_os_scheduler_tick(&s,&next)==NUSANTARA_OS_SCHEDULER_OK&&next->id==low_id);
 low=nusantara_os_scheduler_find(&s,low_id);
 assert(low&&low->last_dispatch_latency_ticks==10u);
 assert(low->max_dispatch_latency_ticks==10u&&low->deadline_misses==1u);
}

static void test_deadline_configuration_validation(void) {
 nusantara_os_scheduler_t s;
 uint64_t id=0u;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_set_dispatch_deadline(NULL,1u,1u)==NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT);
 assert(nusantara_os_scheduler_set_dispatch_deadline(&s,1u,1u)==NUSANTARA_OS_SCHEDULER_NOT_FOUND);
 assert(nusantara_os_scheduler_add(&s,0x5000u,NULL,1u,&id)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_dispatch_deadline(&s,id,0u)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_set_dispatch_deadline(&s,0u,1u)==NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT);
}

int main(void) {
 test_dispatch_latency_and_deadline_boundary();
 test_unblock_starts_a_new_deadline_window();
 test_deadline_configuration_validation();
 puts("Phase 134: scheduler latency and dispatch deadline tests passed");
 return 0;
}
