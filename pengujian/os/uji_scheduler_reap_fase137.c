/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
 nusantara_os_scheduler_t s;
 uint64_t first=0u,second=0u,third=0u;
 nusantara_os_task_t *running=0;
 const nusantara_os_task_t *released;
 nusantara_os_scheduler_init(&s);
 assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x1000u,0,1u,&first)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x2000u,0,1u,&second)==NUSANTARA_OS_SCHEDULER_OK);
 assert(s.count==2u);
 assert(nusantara_os_scheduler_release_terminated(&s,first)==NUSANTARA_OS_SCHEDULER_INVALID_STATE);
 assert(nusantara_os_scheduler_release_terminated(&s,999u)==NUSANTARA_OS_SCHEDULER_NOT_FOUND);
 assert(nusantara_os_scheduler_schedule(&s,&running)==NUSANTARA_OS_SCHEDULER_OK&&running->id==first);
 assert(nusantara_os_scheduler_terminate(&s,first)==NUSANTARA_OS_SCHEDULER_OK);
 assert(s.count==1u);
 /* Select the replacement before releasing the former current slot. */
 assert(nusantara_os_scheduler_schedule(&s,&running)==NUSANTARA_OS_SCHEDULER_OK&&running->id==second);
 assert(nusantara_os_scheduler_release_terminated(&s,first)==NUSANTARA_OS_SCHEDULER_INVALID_STATE);
 assert(nusantara_os_scheduler_acknowledge_switch(&s,first)==NUSANTARA_OS_SCHEDULER_OK);
 assert(nusantara_os_scheduler_release_terminated(&s,first)==NUSANTARA_OS_SCHEDULER_OK);
 assert(s.count==1u);
 assert(nusantara_os_scheduler_find(&s,first)==0);
 assert(nusantara_os_scheduler_add(&s,(uintptr_t)0x3000u,0,1u,&third)==NUSANTARA_OS_SCHEDULER_OK);
 assert(third>second&&s.count==2u);
 released=nusantara_os_scheduler_find(&s,third);
 assert(released&&released->state==NUSANTARA_OS_TASK_READY);
 assert(released->saved_stack_pointer==(uintptr_t)0x3000u);
 assert(released->cpu_ticks==0u&&released->dispatches==0u&&released->preemptions==0u);
 assert(released->ready_wait_ticks==0u&&released->deadline_misses==0u);
 assert(nusantara_os_scheduler_terminate(&s,first)==NUSANTARA_OS_SCHEDULER_NOT_FOUND);
 assert(nusantara_os_scheduler_release_terminated(&s,first)==NUSANTARA_OS_SCHEDULER_NOT_FOUND);
 puts("Phase 137: terminated task slot reclamation contract passed");
 return 0;
}
