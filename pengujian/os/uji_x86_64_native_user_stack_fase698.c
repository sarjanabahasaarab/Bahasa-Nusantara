#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/arch/x86_64/native-user-stack.h"
int main(void) {
 nus_x86_64_native_user_stack s;memset(&s,0,sizeof(s));
 /* Contract-level range assertions are exercised by a deliberately incomplete
  * platform fixture: initialization must reject absent page-table services. */
 assert(nus_x86_64_native_user_stack_init(&s,0,0,0x1000,48,0,0,0,0,0)!=0);
 return 0;
}
