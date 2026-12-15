/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "boot-transition-handoff.h"
int main(void)
{
 nusantara_arm64_boot_transition_handoff_t h;
 memset(&h,0,sizeof(h));
 assert(nusantara_arm64_boot_transition_handoff_valid(&h)==0);
 h.magic=NUSANTARA_ARM64_BOOT_TRANSITION_HANDOFF_MAGIC;
 h.root_physical=0x800000;h.vector_base=0x40000000;h.vector_length=2048;
 h.exception_stack_base=0x40002000;h.exception_stack_length=4096;
 h.exception_stack_top=0x40003000;h.transition_base=0x40000000;h.transition_length=4096;
 assert(nusantara_arm64_boot_transition_handoff_valid(&h)==1);
 h.exception_stack_top++;
 assert(nusantara_arm64_boot_transition_handoff_valid(&h)==0);
 h.exception_stack_top=0x40003000;h.vector_base++;
 assert(nusantara_arm64_boot_transition_handoff_valid(&h)==0);
 return 0;
}
