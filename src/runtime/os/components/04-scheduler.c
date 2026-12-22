#include "04-scheduler.h"
void nus_sched_init(nus_scheduler *s){if(s){s->count=0u;s->cursor=0u;}}
nus_sched_status nus_sched_add(nus_scheduler *s,nus_sched_task t){
 if(!s||t.id==0u||t.priority>31u)return NUS_SCHED_INVALID;
 if(s->count>=NUS_SCHED_MAX_TASKS)return NUS_SCHED_FULL;
 for(size_t i=0;i<s->count;i++)if(s->tasks[i].id==t.id)return NUS_SCHED_INVALID;
 t.runnable=(uint8_t)(t.runnable!=0u);s->tasks[s->count++]=t;return NUS_SCHED_OK;
}
nus_sched_status nus_sched_set_runnable(nus_scheduler *s,uint32_t id,int runnable){
 if(!s||id==0u)return NUS_SCHED_INVALID;
 for(size_t i=0;i<s->count;i++)if(s->tasks[i].id==id){s->tasks[i].runnable=(uint8_t)(runnable!=0);return NUS_SCHED_OK;}
 return NUS_SCHED_INVALID;
}
nus_sched_status nus_sched_next(nus_scheduler *s,uint32_t *id){
 size_t best=NUS_SCHED_MAX_TASKS;
 if(!s||!id)return NUS_SCHED_INVALID;
 for(size_t i=0;i<s->count;i++)if(s->tasks[i].runnable&&(best==NUS_SCHED_MAX_TASKS||s->tasks[i].priority>s->tasks[best].priority||(s->tasks[i].priority==s->tasks[best].priority&&i>=s->cursor)))best=i;
 if(best==NUS_SCHED_MAX_TASKS)return NUS_SCHED_EMPTY;
 *id=s->tasks[best].id;s->cursor=(best+1u)%s->count;return NUS_SCHED_OK;
}
