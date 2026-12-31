/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "native-pit8254.h"
typedef struct fixture {uint16_t ports[16];uint8_t values[16];unsigned count;int fail_at;} fixture;
static int write8(void *ctx,uint16_t port,uint8_t value) {
 fixture *f=(fixture *)ctx;
 if((int)f->count==f->fail_at)return -1;
 assert(f->count<16u);
 f->ports[f->count]=port;f->values[f->count]=value;++f->count;return 0;
}
int main(void) {
 fixture f;memset(&f,0,sizeof(f));f.fail_at=-1;
 nus_x86_64_pit8254_ops ops={&f,write8};nus_x86_64_pit8254 pit;
 assert(nus_x86_64_pit8254_init(&pit,&ops)==0);
 assert(nus_x86_64_pit8254_set_frequency(&pit,100u)==0);
 assert(pit.divisor==11932u);
 assert(pit.actual_hz>99u&&pit.actual_hz<101u);
 assert(f.count==3u&&f.ports[0]==NUS_X86_64_PIT8254_COMMAND&&f.values[0]==0x36u);
 assert(f.ports[1]==NUS_X86_64_PIT8254_CHANNEL0&&f.values[1]==(uint8_t)(pit.divisor&0xffu));
 assert(f.ports[2]==NUS_X86_64_PIT8254_CHANNEL0&&f.values[2]==(uint8_t)(pit.divisor>>8));
 assert(nus_x86_64_pit8254_set_frequency(&pit,0u)!=0);
 assert(nus_x86_64_pit8254_set_frequency(&pit,10000000u)==0&&pit.divisor==1u);
 assert(nus_x86_64_pit8254_set_frequency(&pit,1u)==0&&pit.divisor==65535u);
 f.fail_at=(int)f.count;
 assert(nus_x86_64_pit8254_set_frequency(&pit,250u)!=0);
 assert(pit.requested_hz==1u&&pit.divisor==65535u);
 assert(nus_x86_64_pit8254_init(0,&ops)!=0);
 assert(nus_x86_64_pit8254_set_frequency(0,100u)!=0);
 return 0;
}
