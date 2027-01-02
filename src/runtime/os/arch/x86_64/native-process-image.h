/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_PROCESS_IMAGE_H
#define NUSANTARA_X86_64_NATIVE_PROCESS_IMAGE_H
#include <stddef.h>
#include <stdint.h>
#include "../../components/09-initramfs-rofs.h"
#include "native-elf64-pmm-backend.h"
#include "native-user-stack.h"
#include "native-process-stack-abi.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_process_image_status {
 NUS_X86_64_PROCESS_IMAGE_OK=0,
 NUS_X86_64_PROCESS_IMAGE_INVALID_ARGUMENT,
 NUS_X86_64_PROCESS_IMAGE_ELF_FAILURE,
 NUS_X86_64_PROCESS_IMAGE_STACK_FAILURE,
 NUS_X86_64_PROCESS_IMAGE_CLEANUP_FAILURE,
 NUS_X86_64_PROCESS_IMAGE_STACK_ABI_FAILURE,
 NUS_X86_64_PROCESS_IMAGE_INITRAMFS_FAILURE
} nus_x86_64_process_image_status;
typedef struct nus_x86_64_native_process_image {
 nus_elf64_pmm_backend *elf_backend;
 nus_x86_64_native_user_stack *user_stack;
 nus_elf64_loader_ops elf_ops;
 uint64_t entry_point;
 uint64_t user_stack_top;
 nus_x86_64_process_stack_abi stack_abi;
 uint8_t initialized;
 uint8_t loaded;
} nus_x86_64_native_process_image;
/* Components must share one inactive PML4 and be externally serialized.
 * The caller supplies storage/lifetimes for both managers and their metadata. */
nus_x86_64_process_image_status nus_x86_64_process_image_init(
 nus_x86_64_native_process_image *,nus_elf64_pmm_backend *,
 nus_x86_64_native_user_stack *);
nus_x86_64_process_image_status nus_x86_64_process_image_create(
 nus_x86_64_native_process_image *,const void *,size_t,uint64_t,size_t);
nus_x86_64_process_image_status nus_x86_64_process_image_create_with_stack_abi(
 nus_x86_64_native_process_image *,const void *,size_t,uint64_t,size_t,
 nus_x86_64_process_stack_write_fn,void *);
/* Read an executable regular file from the mounted read-only system seed into
 * caller-owned scratch storage, then create its ELF64 image and initial stack.
 * The archive remains borrowed; scratch storage is not retained after return. */
nus_x86_64_process_image_status nus_x86_64_process_image_create_from_initramfs(
 nus_x86_64_native_process_image *,const char *,void *,size_t,
 uint64_t,size_t,nus_x86_64_process_stack_write_fn,void *);
nus_x86_64_process_image_status nus_x86_64_process_image_destroy(
 nus_x86_64_native_process_image *);
#ifdef __cplusplus
}
#endif
#endif
