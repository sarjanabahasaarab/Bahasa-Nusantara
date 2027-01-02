/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include "native-descriptor-load.h"
int main(void) {
    const nus_x86_64_gdt_tss_ops *g = nus_x86_64_native_arch_gdt_tss_ops();
    const nus_x86_64_idt_ops *i = nus_x86_64_native_arch_idt_ops();
    assert(g != 0 && g->load_gdt != 0 && g->load_task_register != 0);
    assert(i != 0 && i->load_idt != 0);
    assert(g->context == 0 && i->context == 0);
    return 0;
}
