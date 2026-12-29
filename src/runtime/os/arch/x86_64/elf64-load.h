/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_ELF64_LOAD_H
#define NUSANTARA_X86_64_ELF64_LOAD_H
#include <stddef.h>
#include <stdint.h>
#include "elf64-loader.h"
#define NUS_X86_64_ELF64_LOAD_PAGE_SIZE UINT64_C(4096)
#define NUS_X86_64_ELF64_LOAD_MAX_PAGES UINT64_C(4096)
typedef enum {
 NUS_X86_64_ELF64_LOAD_OK=0,
 NUS_X86_64_ELF64_LOAD_INVALID_ARGUMENT,
 NUS_X86_64_ELF64_LOAD_INVALID_IMAGE,
 NUS_X86_64_ELF64_LOAD_UNSUPPORTED_LAYOUT,
 NUS_X86_64_ELF64_LOAD_ADDRESS_SPACE_FAILURE,
 NUS_X86_64_ELF64_LOAD_FRAME_FAILURE,
 NUS_X86_64_ELF64_LOAD_MAPPING_FAILURE,
 NUS_X86_64_ELF64_LOAD_ROLLBACK_FAILURE,
 NUS_X86_64_ELF64_LOAD_IMAGE_TOO_LARGE
} nus_x86_64_elf64_load_status;
/* create_space creates a fresh inactive address space identified by id.
 * allocate_page returns one owned, writable, 4 KiB-aligned physical frame
 * and a writable 4 KiB kernel alias. map_user_page takes ownership of that
 * frame only on success. destroy_space must unmap and release every frame
 * successfully transferred to the space. It must not destroy an active space.
 * On loader failure destroy_space is the transaction rollback boundary. */
typedef struct {
 void *context;
 int (*create_space)(void *, uint64_t id);
 int (*destroy_space)(void *, uint64_t id);
 int (*allocate_page)(void *, uint64_t *physical, uint8_t **alias);
 int (*release_page)(void *, uint64_t physical);
 int (*map_user_page)(void *, uint64_t id, uint64_t virtual_address,
                      uint64_t physical_address, uint8_t writable,
                      uint8_t executable);
} nus_x86_64_elf64_load_ops;
/* Loads static ELF64 into a new inactive address space. Segments must start
 * on 4 KiB boundaries and rounded page ranges must not overlap. No CR3 switch,
 * ring-3 transition, stack setup, or process scheduling occurs here. */
nus_x86_64_elf64_load_status nus_x86_64_elf64_load(
 const nus_x86_64_elf64_load_ops *ops, uint64_t address_space_id,
 const uint8_t *bytes, size_t length, uint64_t *entry_point);
#endif
