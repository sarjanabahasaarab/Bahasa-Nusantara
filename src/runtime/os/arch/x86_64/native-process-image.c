/* SPDX-License-Identifier: Apache-2.0 */
#include "native-process-image.h"
nus_x86_64_process_image_status nus_x86_64_process_image_init(
 nus_x86_64_native_process_image *p,nus_elf64_pmm_backend *elf,
 nus_x86_64_native_user_stack *stack) {
 if(!p||!elf||!stack||p->initialized||!stack->initialized||
    elf->active||elf->committed||elf->page_count||stack->active||
    stack->page_count||elf->pml4_physical!=stack->pml4_physical||
    elf->page_tables!=stack->page_table||
    elf->physical_address_bits!=stack->physical_address_bits)
  return NUS_X86_64_PROCESS_IMAGE_INVALID_ARGUMENT;
 p->elf_backend=elf;p->user_stack=stack;p->entry_point=0;
 p->user_stack_top=0;p->stack_abi=(nus_x86_64_process_stack_abi){0};p->loaded=0;p->initialized=1;
 nus_elf64_pmm_backend_make_ops(elf,&p->elf_ops);
 return NUS_X86_64_PROCESS_IMAGE_OK;
}
nus_x86_64_process_image_status nus_x86_64_process_image_create(
 nus_x86_64_native_process_image *p,const void *image,size_t image_size,
 uint64_t stack_base,size_t stack_pages) {
 uint64_t entry=0;
 if(!p||!p->initialized||p->loaded||!image||!image_size||
    !stack_pages)return NUS_X86_64_PROCESS_IMAGE_INVALID_ARGUMENT;
 if(nus_elf64_load_user_image(image,image_size,&p->elf_ops,&entry)!=NUS_ELF64_LOAD_OK) {
  /* The loader invokes abort after a backend transaction fails, but abort is
   * best-effort: an unmap or frame-release failure can leave owned pages.
   * Do not report a clean ELF failure while retaining a poisoned backend that
   * cannot be used for a later create attempt. Preserve ownership metadata if
   * cleanup itself fails so the caller can retry process_image_destroy(). */
  if(p->elf_backend->active ||
     ((p->elf_backend->page_count || p->elf_backend->committed) &&
      nus_elf64_pmm_backend_destroy(p->elf_backend)!=0))
   return NUS_X86_64_PROCESS_IMAGE_CLEANUP_FAILURE;
  return NUS_X86_64_PROCESS_IMAGE_ELF_FAILURE;
 }
 if(nus_x86_64_native_user_stack_create(p->user_stack,stack_base,stack_pages)!=0) {
  if(nus_x86_64_native_user_stack_destroy(p->user_stack)!=0||
     nus_elf64_pmm_backend_destroy(p->elf_backend)!=0)
   return NUS_X86_64_PROCESS_IMAGE_CLEANUP_FAILURE;
  return NUS_X86_64_PROCESS_IMAGE_STACK_FAILURE;
 }
 p->entry_point=entry;p->user_stack_top=p->user_stack->stack_top;p->loaded=1;
 return NUS_X86_64_PROCESS_IMAGE_OK;
}
nus_x86_64_process_image_status nus_x86_64_process_image_create_with_stack_abi(
 nus_x86_64_native_process_image *p,const void *image,size_t image_size,
 uint64_t stack_base,size_t stack_pages,
 nus_x86_64_process_stack_write_fn write_user,void *write_context) {
 nus_x86_64_process_image_status status;
 int stack_status;
 if(!p||!p->initialized||!write_user)
  return NUS_X86_64_PROCESS_IMAGE_INVALID_ARGUMENT;
 status=nus_x86_64_process_image_create(p,image,image_size,stack_base,stack_pages);
 if(status!=NUS_X86_64_PROCESS_IMAGE_OK)return status;
 stack_status=(int)nus_x86_64_process_stack_abi_build(
  stack_base,p->user_stack_top,write_user,write_context,&p->stack_abi);
 if(stack_status!=(int)NUS_X86_64_PROCESS_STACK_ABI_OK) {
  if(nus_x86_64_process_image_destroy(p)!=NUS_X86_64_PROCESS_IMAGE_OK)
   return NUS_X86_64_PROCESS_IMAGE_CLEANUP_FAILURE;
  return NUS_X86_64_PROCESS_IMAGE_STACK_ABI_FAILURE;
 }
 return NUS_X86_64_PROCESS_IMAGE_OK;
}
nus_x86_64_process_image_status nus_x86_64_process_image_create_from_initramfs(
 nus_x86_64_native_process_image *p,const char *path,void *scratch,
 size_t scratch_capacity,uint64_t stack_base,size_t stack_pages,
 nus_x86_64_process_stack_write_fn write_user,void *write_context) {
 nus_initramfs_rofs_node node;
 size_t bytes_read=0u;
 if(!p||!p->initialized||p->loaded||!path||!scratch||
    !scratch_capacity||!write_user)
  return NUS_X86_64_PROCESS_IMAGE_INVALID_ARGUMENT;
 if(nus_initramfs_rofs_lookup(path,&node)!=NUS_INITRAMFS_ROFS_OK||
    node.kind!=NUS_INITRAMFS_NEWC_REGULAR||(node.mode&0111u)==0u||
    node.size==0u||node.size>scratch_capacity||
    node.size>NUS_ELF64_USER_MAX_IMAGE_BYTES)
  return NUS_X86_64_PROCESS_IMAGE_INITRAMFS_FAILURE;
 if(nus_initramfs_rofs_read(path,0u,scratch,node.size,&bytes_read)!=
      NUS_INITRAMFS_ROFS_OK||bytes_read!=node.size)
  return NUS_X86_64_PROCESS_IMAGE_INITRAMFS_FAILURE;
 return nus_x86_64_process_image_create_with_stack_abi(
  p,scratch,node.size,stack_base,stack_pages,write_user,write_context);
}
nus_x86_64_process_image_status nus_x86_64_process_image_destroy(
 nus_x86_64_native_process_image *p) {
 if(!p||!p->initialized)return NUS_X86_64_PROCESS_IMAGE_INVALID_ARGUMENT;
 if(nus_x86_64_native_user_stack_destroy(p->user_stack)!=0)
  return NUS_X86_64_PROCESS_IMAGE_CLEANUP_FAILURE;
 if(nus_elf64_pmm_backend_destroy(p->elf_backend)!=0)
  return NUS_X86_64_PROCESS_IMAGE_CLEANUP_FAILURE;
 p->entry_point=0;p->user_stack_top=0;
 p->stack_abi=(nus_x86_64_process_stack_abi){0};
 p->loaded=0;p->initialized=0;
 p->elf_backend=0;p->user_stack=0;
 return NUS_X86_64_PROCESS_IMAGE_OK;
}
