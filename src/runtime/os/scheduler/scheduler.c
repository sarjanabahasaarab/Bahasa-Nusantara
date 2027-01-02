/* SPDX-License-Identifier: Apache-2.0 */
#include "scheduler.h"

#define NUSANTARA_OS_SCHEDULER_OWNER_MAGIC UINT64_C(0x4e55534153434844)

nusantara_os_scheduler_status_t nusantara_os_scheduler_claim_owner(
    nusantara_os_scheduler_t *scheduler, uint32_t logical_cpu_id)
{
    if (scheduler == NULL)
        return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
    if (scheduler->ownership_magic != 0u)
        return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
    scheduler->owner_cpu_id = logical_cpu_id;
    scheduler->ownership_reserved = 0u;
    scheduler->ownership_magic = NUSANTARA_OS_SCHEDULER_OWNER_MAGIC;
    return NUSANTARA_OS_SCHEDULER_OK;
}

int nusantara_os_scheduler_owner_claimed(
    const nusantara_os_scheduler_t *scheduler)
{
    /* Any nonzero marker blocks legacy fallback; owner_matches validates it. */
    return scheduler != NULL && scheduler->ownership_magic != 0u;
}

int nusantara_os_scheduler_owner_matches(
    const nusantara_os_scheduler_t *scheduler, uint32_t logical_cpu_id)
{
    return scheduler != NULL &&
        scheduler->ownership_magic == NUSANTARA_OS_SCHEDULER_OWNER_MAGIC &&
        scheduler->owner_cpu_id == logical_cpu_id &&
        scheduler->ownership_reserved == 0u;
}

static void count_up(uint64_t *value) { if (*value != UINT64_MAX) ++*value; }
static uint64_t scheduling_priority(const nusantara_os_scheduler_t *s,const nusantara_os_task_t *t) {
 uint64_t interval=s->aging_interval_ticks?s->aging_interval_ticks:NUSANTARA_OS_SCHEDULER_DEFAULT_AGING_INTERVAL;
 uint64_t age=t->ready_wait_ticks/interval;
 if(age>UINT64_MAX-(uint64_t)t->effective_priority)return UINT64_MAX;
 return (uint64_t)t->effective_priority+age;
}
static nusantara_os_task_t *find_mut(nusantara_os_scheduler_t *s,uint64_t id) {
 size_t i;for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i)
  if(s->tasks[i].state!=NUSANTARA_OS_TASK_UNUSED&&s->tasks[i].id==id)return &s->tasks[i];
 return NULL;
}
const nusantara_os_task_t *nusantara_os_scheduler_find(const nusantara_os_scheduler_t *s,uint64_t id) {
 size_t i;if(!s||id==0u)return NULL;
 for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i)
  if(s->tasks[i].state!=NUSANTARA_OS_TASK_UNUSED&&s->tasks[i].id==id)return &s->tasks[i];
 return NULL;
}
void nusantara_os_scheduler_init(nusantara_os_scheduler_t *s) {
 size_t i;if(!s)return;
 for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i){
  s->tasks[i].id=0u;s->tasks[i].saved_stack_pointer=0u;s->tasks[i].architecture_context=NULL;
  s->tasks[i].quantum=0u;s->tasks[i].remaining=0u;s->tasks[i].state=NUSANTARA_OS_TASK_UNUSED;
  s->tasks[i].base_priority=0u;s->tasks[i].effective_priority=0u;
  s->tasks[i].cpu_ticks=0u;s->tasks[i].dispatches=0u;s->tasks[i].preemptions=0u;
  s->tasks[i].ready_wait_ticks=0u;s->tasks[i].max_ready_wait_ticks=0u;s->tasks[i].ready_wait_events=0u;
  s->tasks[i].ready_since_tick=0u;s->tasks[i].last_dispatch_latency_ticks=0u;
  s->tasks[i].max_dispatch_latency_ticks=0u;s->tasks[i].dispatch_deadline_ticks=0u;s->tasks[i].deadline_misses=0u;s->tasks[i].switch_acknowledged=0u;
 }
 s->ownership_magic=0u;s->owner_cpu_id=0u;s->ownership_reserved=0u;
 s->count=0u;s->current=0u;s->next_id=1u;s->has_current=0u;
 s->total_ticks=0u;s->context_switches=0u;s->total_preemptions=0u;s->aging_interval_ticks=NUSANTARA_OS_SCHEDULER_DEFAULT_AGING_INTERVAL;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_add(nusantara_os_scheduler_t *s,uintptr_t sp,void *ctx,uint32_t q,uint64_t *id) {
 size_t i;if(!id)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 *id=0u;
 if(!s||sp==0u)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 if(q==0u)q=NUSANTARA_OS_SCHEDULER_DEFAULT_QUANTUM;
 for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i)if(s->tasks[i].state==NUSANTARA_OS_TASK_UNUSED){
  uint64_t n;if(s->next_id==0u)return NUSANTARA_OS_SCHEDULER_FULL;n=s->next_id++;
  s->tasks[i].id=n;s->tasks[i].saved_stack_pointer=sp;s->tasks[i].architecture_context=ctx;
  s->tasks[i].quantum=q;s->tasks[i].remaining=q;s->tasks[i].state=NUSANTARA_OS_TASK_READY;
  s->tasks[i].base_priority=0u;s->tasks[i].effective_priority=0u;
  s->tasks[i].cpu_ticks=0u;s->tasks[i].dispatches=0u;s->tasks[i].preemptions=0u;
  s->tasks[i].ready_wait_ticks=0u;s->tasks[i].max_ready_wait_ticks=0u;s->tasks[i].ready_wait_events=0u;
  s->tasks[i].ready_since_tick=s->total_ticks;s->tasks[i].last_dispatch_latency_ticks=0u;
  s->tasks[i].max_dispatch_latency_ticks=0u;s->tasks[i].dispatch_deadline_ticks=0u;s->tasks[i].deadline_misses=0u;s->tasks[i].switch_acknowledged=0u;
  ++s->count;*id=n;return NUSANTARA_OS_SCHEDULER_OK;
 }
 return NUSANTARA_OS_SCHEDULER_FULL;
}
static void record_dispatch_latency(nusantara_os_scheduler_t *s,nusantara_os_task_t *t) {
 uint64_t latency=s->total_ticks>=t->ready_since_tick?s->total_ticks-t->ready_since_tick:0u;
 t->last_dispatch_latency_ticks=latency;
 if(latency>t->max_dispatch_latency_ticks)t->max_dispatch_latency_ticks=latency;
 if(t->dispatch_deadline_ticks!=0u&&latency>t->dispatch_deadline_ticks)count_up(&t->deadline_misses);
}
static nusantara_os_task_t *choose_next(nusantara_os_scheduler_t *s) {
 size_t off,start=s->has_current?(s->current+1u)%NUSANTARA_OS_SCHEDULER_MAX_TASKS:0u;
 nusantara_os_task_t *best=NULL;size_t best_i=0u;
 for(off=0;off<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++off){
  size_t i=(start+off)%NUSANTARA_OS_SCHEDULER_MAX_TASKS;nusantara_os_task_t *t=&s->tasks[i];
  if(t->state==NUSANTARA_OS_TASK_READY&&(!best||scheduling_priority(s,t)>scheduling_priority(s,best))){best=t;best_i=i;}
 }
 if(s->has_current&&s->current<NUSANTARA_OS_SCHEDULER_MAX_TASKS&&s->tasks[s->current].state==NUSANTARA_OS_TASK_RUNNING){
  nusantara_os_task_t *cur=&s->tasks[s->current];
  if(!best||(uint64_t)cur->effective_priority>scheduling_priority(s,best)){cur->remaining=cur->quantum;return cur;}
 }
 if(!best)return NULL;
 if(s->has_current&&s->current<NUSANTARA_OS_SCHEDULER_MAX_TASKS&&s->current!=best_i){
  if(s->tasks[s->current].state==NUSANTARA_OS_TASK_RUNNING){
   s->tasks[s->current].state=NUSANTARA_OS_TASK_READY;
   s->tasks[s->current].ready_since_tick=s->total_ticks;
  }
  count_up(&s->context_switches);
 }
 s->current=best_i;s->has_current=1u;best->state=NUSANTARA_OS_TASK_RUNNING;best->remaining=best->quantum;
 record_dispatch_latency(s,best);
 if(best->ready_wait_ticks>0u) {
  if(best->ready_wait_ticks>best->max_ready_wait_ticks)best->max_ready_wait_ticks=best->ready_wait_ticks;
  count_up(&best->ready_wait_events);best->ready_wait_ticks=0u;
 }
 count_up(&best->dispatches);return best;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_schedule(nusantara_os_scheduler_t *s,nusantara_os_task_t **next) {
 nusantara_os_task_t *t;if(!s||!next)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 t=choose_next(s);if(!t){*next=NULL;return NUSANTARA_OS_SCHEDULER_NO_RUNNABLE_TASK;}*next=t;return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_tick(nusantara_os_scheduler_t *s,nusantara_os_task_t **next) {
 size_t i;uint64_t highest_ready=0u;int has_higher_ready=0;
 if(!s||!next)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 count_up(&s->total_ticks);
 for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i)
  if(s->tasks[i].state==NUSANTARA_OS_TASK_READY)count_up(&s->tasks[i].ready_wait_ticks);
 if(!s->has_current||s->current>=NUSANTARA_OS_SCHEDULER_MAX_TASKS||s->tasks[s->current].state!=NUSANTARA_OS_TASK_RUNNING)return nusantara_os_scheduler_schedule(s,next);
 count_up(&s->tasks[s->current].cpu_ticks);
 for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i) {
  const nusantara_os_task_t *candidate=&s->tasks[i];
  if(candidate->state==NUSANTARA_OS_TASK_READY&&
     (!has_higher_ready||scheduling_priority(s,candidate)>highest_ready)) {
   highest_ready=scheduling_priority(s,candidate);has_higher_ready=1;
  }
 }
 if(has_higher_ready&&highest_ready>(uint64_t)s->tasks[s->current].effective_priority) {
  count_up(&s->tasks[s->current].preemptions);count_up(&s->total_preemptions);
  return nusantara_os_scheduler_schedule(s,next);
 }
 if(s->tasks[s->current].remaining>0u)--s->tasks[s->current].remaining;
 if(s->tasks[s->current].remaining==0u)return nusantara_os_scheduler_schedule(s,next);
 *next=&s->tasks[s->current];return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_block(nusantara_os_scheduler_t *s,uint64_t id) {
 nusantara_os_task_t*t;if(!s)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;t=find_mut(s,id);
 if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 if(t->state!=NUSANTARA_OS_TASK_READY&&t->state!=NUSANTARA_OS_TASK_RUNNING)return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 t->state=NUSANTARA_OS_TASK_BLOCKED;return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_unblock(nusantara_os_scheduler_t *s,uint64_t id) {
 nusantara_os_task_t*t;if(!s)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;t=find_mut(s,id);
 if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 if(t->state!=NUSANTARA_OS_TASK_BLOCKED)return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 t->state=NUSANTARA_OS_TASK_READY;t->remaining=t->quantum;t->ready_since_tick=s->total_ticks;t->ready_wait_ticks=0u;return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_terminate(nusantara_os_scheduler_t *s,uint64_t id) {
 nusantara_os_task_t*t;if(!s)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;t=find_mut(s,id);
 if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 if(t->state==NUSANTARA_OS_TASK_TERMINATED)return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 t->state=NUSANTARA_OS_TASK_TERMINATED;
 t->switch_acknowledged=(uint8_t)(!(s->has_current&&s->current<NUSANTARA_OS_SCHEDULER_MAX_TASKS&&
                                  &s->tasks[s->current]==t));
 if(s->count>0u)
  --s->count;
 return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_acknowledge_switch(
    nusantara_os_scheduler_t *s,uint64_t id)
{
 nusantara_os_task_t *t,*current;
 if(!s||id==0u)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 t=find_mut(s,id);
 if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 if(t->state!=NUSANTARA_OS_TASK_TERMINATED||t->switch_acknowledged)
  return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 if(!s->has_current||s->current>=NUSANTARA_OS_SCHEDULER_MAX_TASKS)
  return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 current=&s->tasks[s->current];
 if(current==t||current->state!=NUSANTARA_OS_TASK_RUNNING)
  return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 /* Caller contract: this is invoked from the replacement task's execution context. */
 t->switch_acknowledged=1u;
 return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_acknowledge_idle(
    nusantara_os_scheduler_t *s,uint64_t id)
{
 nusantara_os_task_t *t;
 size_t i;
 if(!s||id==0u)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 t=find_mut(s,id);
 if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 if(t->state!=NUSANTARA_OS_TASK_TERMINATED||t->switch_acknowledged||
    !s->has_current||s->current>=NUSANTARA_OS_SCHEDULER_MAX_TASKS||
    &s->tasks[s->current]!=t)
  return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;i++)
  if(s->tasks[i].state==NUSANTARA_OS_TASK_READY||
     s->tasks[i].state==NUSANTARA_OS_TASK_RUNNING)
   return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 /* Caller contract: CPU has already left the task stack and resumed on idle stack. */
 s->has_current=0u;
 s->current=0u;
 t->switch_acknowledged=1u;
 return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_release_terminated(nusantara_os_scheduler_t *s,uint64_t id) {
 nusantara_os_task_t *t;
 if(!s||id==0u)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 t=find_mut(s,id);
 if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 if(t->state!=NUSANTARA_OS_TASK_TERMINATED||!t->switch_acknowledged)return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 /* A terminated task may still own the active scheduler context/stack. */
 if(s->has_current&&s->current<NUSANTARA_OS_SCHEDULER_MAX_TASKS&&
    &s->tasks[s->current]==t)
  return NUSANTARA_OS_SCHEDULER_INVALID_STATE;
 /* Termination already removed this task from the active count. Keep IDs monotonic. */
 *t=(nusantara_os_task_t){0};
 return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_set_priority(nusantara_os_scheduler_t *s,uint64_t id,uint32_t p) {
 nusantara_os_task_t*t;if(!s||!id)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;t=find_mut(s,id);
 if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 t->base_priority=p;t->effective_priority=p;return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_set_effective_priority(nusantara_os_scheduler_t *s,uint64_t id,uint32_t p) {
 nusantara_os_task_t*t;if(!s||!id)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;t=find_mut(s,id);
 if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 t->effective_priority=p;return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_reset_effective_priorities(nusantara_os_scheduler_t *s) {
 size_t i;if(!s)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;++i)if(s->tasks[i].state!=NUSANTARA_OS_TASK_UNUSED)s->tasks[i].effective_priority=s->tasks[i].base_priority;
 return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_set_aging_interval(nusantara_os_scheduler_t *s,uint64_t ticks) {
 if(!s||ticks==0u)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 s->aging_interval_ticks=ticks;return NUSANTARA_OS_SCHEDULER_OK;
}
nusantara_os_scheduler_status_t nusantara_os_scheduler_set_dispatch_deadline(nusantara_os_scheduler_t *s,uint64_t id,uint64_t ticks) {
 nusantara_os_task_t *t;if(!s||id==0u)return NUSANTARA_OS_SCHEDULER_INVALID_ARGUMENT;
 t=find_mut(s,id);if(!t)return NUSANTARA_OS_SCHEDULER_NOT_FOUND;
 t->dispatch_deadline_ticks=ticks;return NUSANTARA_OS_SCHEDULER_OK;
}
