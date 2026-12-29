/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_ELF64_LOADER_H
#define NUSANTARA_X86_64_ELF64_LOADER_H
#include <stddef.h>
#include <stdint.h>
#define NUS_X86_64_ELF64_MAX_SEGMENTS 32u
#define NUS_X86_64_ELF64_USER_MIN UINT64_C(0x0000000000010000)
#define NUS_X86_64_ELF64_USER_MAX UINT64_C(0x0000800000000000)
typedef enum {
 NUS_X86_64_ELF64_OK=0, NUS_X86_64_ELF64_INVALID_ARGUMENT,
 NUS_X86_64_ELF64_BAD_HEADER, NUS_X86_64_ELF64_UNSUPPORTED_FORMAT,
 NUS_X86_64_ELF64_TRUNCATED, NUS_X86_64_ELF64_TOO_MANY_SEGMENTS,
 NUS_X86_64_ELF64_INVALID_SEGMENT, NUS_X86_64_ELF64_OVERLAP,
 NUS_X86_64_ELF64_ENTRY_NOT_EXECUTABLE, NUS_X86_64_ELF64_UNSUPPORTED_DYNAMIC
} nus_x86_64_elf64_status;
typedef struct {
 uint64_t file_offset,virtual_address,file_size,memory_size,alignment;
 uint32_t flags;
} nus_x86_64_elf64_segment;
typedef struct {
 uint64_t entry_point,total_memory_size;
 size_t segment_count;
 nus_x86_64_elf64_segment segments[NUS_X86_64_ELF64_MAX_SEGMENTS];
} nus_x86_64_elf64_image;
/* Validate static little-endian ELF64 ET_EXEC for x86_64 only.
 * No allocation, mapping, relocation, or address-space mutation occurs. */
nus_x86_64_elf64_status nus_x86_64_elf64_validate(
 const uint8_t *bytes,size_t length,nus_x86_64_elf64_image *image);
#endif
