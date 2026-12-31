/* SPDX-License-Identifier: Apache-2.0 */
#include "native-pit8254.h"
int nus_x86_64_pit8254_init(nus_x86_64_pit8254 *pit,const nus_x86_64_pit8254_ops *ops) {
 if(!pit||!ops||!ops->write8)return -1;
 pit->ops=ops;pit->requested_hz=0u;pit->actual_hz=0u;
 pit->divisor=0u;pit->initialized=1u;pit->reserved=0u;
 return 0;
}
int nus_x86_64_pit8254_set_frequency(nus_x86_64_pit8254 *pit,uint32_t hz) {
 uint32_t divisor,actual;
 if(!pit||pit->initialized!=1u||pit->reserved!=0u||!pit->ops||!pit->ops->write8||hz==0u)return -1;
 /* Round to nearest divisor; legal hardware divisor range is 1..65535. */
 divisor=(NUS_X86_64_PIT8254_BASE_HZ+(hz/2u))/hz;
 if(divisor<1u)divisor=1u;
 if(divisor>65535u)divisor=65535u;
 actual=(NUS_X86_64_PIT8254_BASE_HZ+divisor/2u)/divisor;
 if(pit->ops->write8(pit->ops->context,NUS_X86_64_PIT8254_COMMAND,0x36u)!=0||
    pit->ops->write8(pit->ops->context,NUS_X86_64_PIT8254_CHANNEL0,(uint8_t)(divisor&0xffu))!=0||
    pit->ops->write8(pit->ops->context,NUS_X86_64_PIT8254_CHANNEL0,(uint8_t)(divisor>>8))!=0)return -2;
 pit->requested_hz=hz;pit->actual_hz=actual;pit->divisor=(uint16_t)divisor;
 return 0;
}
