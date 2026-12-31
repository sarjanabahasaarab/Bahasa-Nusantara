/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_ELF64_LOADER_H
#define NUSANTARA_X86_64_NATIVE_ELF64_LOADER_H
#include <stddef.h>
#include <stdint.h>
#define NUS_ELF64_USER_MAX_SEGMENTS 16u
#define NUS_ELF64_USER_MAX_IMAGE_BYTES (16u * 1024u * 1024u)
typedef enum { NUS_ELF64_LOAD_OK=0,NUS_ELF64_LOAD_INVALID_ARGUMENT=1,NUS_ELF64_LOAD_BAD_FORMAT=2,NUS_ELF64_LOAD_RANGE=3,NUS_ELF64_LOAD_UNSUPPORTED=4,NUS_ELF64_LOAD_BACKEND=5 } nus_elf64_load_result;
typedef struct { void *context; int (*begin)(void*); int (*map)(void*,uint64_t,uint64_t,uint8_t,uint8_t); int (*copy)(void*,uint64_t,const uint8_t*,size_t); int (*zero)(void*,uint64_t,size_t); int (*commit)(void*); void (*abort)(void*); } nus_elf64_loader_ops;
/* Backend abort must transactionally restore the address space after any failure. */
nus_elf64_load_result nus_elf64_load_user_image(const void*,size_t,const nus_elf64_loader_ops*,uint64_t*);
#endif
