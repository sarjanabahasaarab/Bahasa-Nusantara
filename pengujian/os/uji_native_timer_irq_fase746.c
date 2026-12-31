/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/native-timer-irq.h"
#include <assert.h>
#include <stdint.h>
static unsigned eoi_calls;
static void eoi(void *context){assert(context==&eoi_calls);++eoi_calls;}
int main(void){
 nus_x86_64_reschedule_gate gate;
 nus_x86_64_timer_irq timer;
 nus_x86_64_timer_irq_ops ops={&eoi_calls,eoi};
 nus_x86_64_timer_irq_frame frame={0};
 uint32_t pending=0u;
 assert(nus_x86_64_reschedule_gate_init(&gate)==NUS_X86_64_RESCHEDULE_GATE_OK);
 assert(nus_x86_64_timer_irq_init(&timer,&ops,&gate)==0);
 frame.vector=NUS_X86_64_TIMER_IRQ_VECTOR;
 nus_x86_64_timer_irq_dispatch(&frame);
 assert(timer.ticks==1u&&timer.eoi_count==1u&&eoi_calls==1u);
 assert(nus_x86_64_reschedule_gate_consume(&gate,&pending)==NUS_X86_64_RESCHEDULE_GATE_OK&&pending==1u);
 nus_x86_64_timer_irq_dispatch(&frame);
 nus_x86_64_timer_irq_dispatch(&frame);
 assert(timer.ticks==3u&&timer.eoi_count==3u&&eoi_calls==3u);
 assert(nus_x86_64_reschedule_gate_consume(&gate,&pending)==NUS_X86_64_RESCHEDULE_GATE_OK&&pending==1u);
 assert(nus_x86_64_timer_irq_init(&timer,&ops,&gate)==-2);
 return 0;
}
