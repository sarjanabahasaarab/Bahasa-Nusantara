/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/ring3-launch-preflight.h"
#include <assert.h>
#include <stdint.h>
int main(void) {
 nus_x86_64_native_process_image image={0};
 nus_x86_64_native_user_stack user_stack={0};
 nus_elf64_pmm_backend elf={0};
 nus_elf64_pmm_page elf_page={0};
 nus_x86_64_user_entry_context entry={0};
 nus_x86_64_kernel_stack_pmm_t kernel={0};
 nus_x86_64_native_gdt_tss gdt={0};
 nus_x86_64_ring3_launch_packet packet={0};
 nus_x86_64_page_table_ops page_table={0};
 uint64_t frames[2]={0x3000u,0x4000u};
 uint8_t mapped[2]={1u,1u};
 uint8_t user_mapped[2]={1u,1u};
 uint64_t base=NUS_X86_64_KERNEL_STACK_HIGHER_HALF+UINT64_C(0x20000);
 uint64_t top=base+2u*NUS_X86_64_PT_PAGE_SIZE;
 elf.pml4_physical=0x1000u;elf.physical_address_bits=52u;elf.committed=1u;elf.pages=&elf_page;elf.page_count=1u;
 elf_page.virtual_page=0x400000u;elf_page.executable=1u;elf_page.mapped=1u;
 user_stack.pml4_physical=0x1000u;user_stack.physical_address_bits=52u;user_stack.initialized=1u;user_stack.active=1u;
 user_stack.stack_base=0x70000000u;user_stack.stack_top=0x70002000u;user_stack.page_count=2u;user_stack.capacity=2u;user_stack.mapped=user_mapped;
 image.initialized=1u;image.loaded=1u;image.elf_backend=&elf;
 image.user_stack=&user_stack;image.entry_point=0x400000u;
 entry.ready_for_iret=1u;entry.iret.rip=0x400000u;
 entry.iret.cs=NUS_X86_64_USER_CODE_SELECTOR;
 entry.iret.ss=NUS_X86_64_USER_DATA_SELECTOR;
 entry.iret.rflags=NUS_X86_64_USER_INITIAL_RFLAGS;
 entry.iret.rsp=0x70001ff8u;entry.initial_return_slot=entry.iret.rsp;
 kernel.initialized=1u;kernel.active=1u;kernel.pml4_physical=0x1000u;kernel.physical_address_bits=52u;kernel.page_table=&page_table;
 kernel.stack_base=base;kernel.page_count=2u;kernel.capacity=2u;
 kernel.frame_storage=frames;kernel.mapped_storage=mapped;
 gdt.initialized=1u;gdt.installed=1u;gdt.tss_address=0xffff800000001000u;
 gdt.tss.rsp0=top;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_OK);
 assert(packet.validated==1u&&packet.pml4_physical==0x1000u);
 assert(packet.kernel_stack_top==top&&packet.user_frame.rip==0x400000u);

 /* Every allocator feeding this address space must enforce the same CPU
  * physical-address width; a wider user allocator could return unreachable frames. */
 elf.physical_address_bits=48u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_IMAGE_MISMATCH);
 assert(packet.validated==0u&&packet.pml4_physical==0u);
 elf.physical_address_bits=52u;
 user_stack.physical_address_bits=48u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_IMAGE_MISMATCH);
 assert(packet.validated==0u&&packet.pml4_physical==0u);
 user_stack.physical_address_bits=52u;

 /* PML4 root must fit the physical-address width reported for this CPU. */
 elf.pml4_physical=UINT64_C(1)<<52;
 user_stack.pml4_physical=elf.pml4_physical;
 kernel.pml4_physical=elf.pml4_physical;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_IMAGE_MISMATCH);
 assert(packet.validated==0u&&packet.pml4_physical==0u);
 elf.pml4_physical=0x1000u;user_stack.pml4_physical=0x1000u;kernel.pml4_physical=0x1000u;

 entry.iret.rip=0x500000u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY);
 entry.iret.rip=0x400000u;entry.iret.rsp=0x70003000u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY);
 entry.iret.rsp=0x70001ff8u;user_mapped[1]=0u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY);
 user_mapped[1]=1u;
 entry.sysv_process_stack=1u;entry.iret.rsp=0x70001fd0u;
 entry.initial_return_slot=0u;entry.initial_return_value=0u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_OK);
 entry.iret.rsp=0x70001fd8u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY);
 entry.sysv_process_stack=0u;entry.iret.rsp=0x70001ff8u;
 entry.initial_return_slot=entry.iret.rsp;
 entry.ready_for_iret=0u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY);
 assert(packet.validated==0u&&packet.pml4_physical==0u);
 entry.ready_for_iret=2u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY);
 entry.ready_for_iret=1u;entry.sysv_process_stack=2u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_USER_FRAME_NOT_READY);
 entry.sysv_process_stack=0u; entry.ready_for_iret=1u;gdt.tss.rsp0=top-16u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_TSS_INVALID);
 gdt.tss.rsp0=top;mapped[1]=0u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID);
 mapped[1]=1u;frames[1]=UINT64_C(1)<<52;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID);
 frames[1]=0x4000u;kernel.physical_address_bits=53u;
 /* Unsupported kernel physical width is rejected before allocator mismatch. */
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID);
 assert(packet.validated==0u&&packet.pml4_physical==0u);
 kernel.physical_address_bits=52u;kernel.pml4_physical=0x2000u;
 assert(nus_x86_64_ring3_launch_preflight(&image,&entry,&kernel,&gdt,&packet)==NUS_X86_64_LAUNCH_IMAGE_MISMATCH);
 return 0;
}
