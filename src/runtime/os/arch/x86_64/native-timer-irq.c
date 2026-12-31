/* SPDX-License-Identifier: Apache-2.0 */
#include "native-timer-irq.h"
static nus_x86_64_timer_irq *active_timer;
int nus_x86_64_timer_irq_init(nus_x86_64_timer_irq *timer,
 const nus_x86_64_timer_irq_ops *ops,
 nus_x86_64_reschedule_gate *gate) {
 if(!timer||!ops||!ops->end_of_interrupt||!gate||gate->pending>1u||gate->reserved!=0u)
  return -1;
 if(active_timer!=0)return -2;
 timer->ops=ops;timer->reschedule_gate=gate;
 timer->ticks=0u;timer->eoi_count=0u;timer->initialized=1u;timer->reserved=0u;
 active_timer=timer;
 return 0;
}
void nus_x86_64_timer_irq_dispatch(nus_x86_64_timer_irq_frame *frame) {
 nus_x86_64_timer_irq *timer=active_timer;
 if(timer==0||timer->initialized!=1u||timer->reserved!=0u||
    frame==0||frame->vector!=NUS_X86_64_TIMER_IRQ_VECTOR) {
  for(;;) { }
 }
 if(timer->ticks!=UINT64_MAX)++timer->ticks;
 if(timer->eoi_count!=UINT64_MAX)++timer->eoi_count;
 /* Acknowledge the interrupt before exposing deferred work to the safe point. */
 timer->ops->end_of_interrupt(timer->ops->context);
 if(nus_x86_64_reschedule_gate_request(timer->reschedule_gate)!=NUS_X86_64_RESCHEDULE_GATE_OK) {
  for(;;) { }
 }
}
