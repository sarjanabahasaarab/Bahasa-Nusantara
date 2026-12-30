/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_USER_MEMORY_H
#define NUSANTARA_X86_64_NATIVE_USER_MEMORY_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_USER_COPY_MAX_BYTES (1024u * 1024u)
typedef enum nus_x86_64_user_memory_access {
    NUS_X86_64_USER_READ = 1u,
    NUS_X86_64_USER_WRITE = 2u
} nus_x86_64_user_memory_access;
typedef enum nus_x86_64_user_memory_status {
    NUS_X86_64_USER_MEMORY_OK = 0,
    NUS_X86_64_USER_MEMORY_INVALID_ARGUMENT,
    NUS_X86_64_USER_MEMORY_RANGE_INVALID,
    NUS_X86_64_USER_MEMORY_TOO_LARGE,
    NUS_X86_64_USER_MEMORY_DENIED,
    NUS_X86_64_USER_MEMORY_FAULT
} nus_x86_64_user_memory_status;
/*
 * validate must inspect every page in the caller's current address space and
 * confirm the requested access (READ for copy-in, WRITE for copy-out).
 * transfer must use fault-safe kernel access, return 0 only after all bytes
 * transfer, and must not expose a partially copied result as success.
 * The caller must hold the address-space lifetime/serialization guard across
 * validation and transfer to prevent unmap/remap races.
 */
typedef struct nus_x86_64_user_memory_ops {
    void *context;
    int (*validate)(void *, uint64_t, size_t, nus_x86_64_user_memory_access);
    int (*copy_from_user)(void *, void *, uint64_t, size_t);
    int (*copy_to_user)(void *, uint64_t, const void *, size_t);
} nus_x86_64_user_memory_ops;
typedef struct nus_x86_64_user_memory {
    const nus_x86_64_user_memory_ops *ops;
    uint32_t initialized;
} nus_x86_64_user_memory;
int nus_x86_64_user_memory_init(nus_x86_64_user_memory *,
                                const nus_x86_64_user_memory_ops *);
nus_x86_64_user_memory_status nus_x86_64_copy_from_user(
    const nus_x86_64_user_memory *, void *kernel_destination,
    uint64_t user_source, size_t length);
nus_x86_64_user_memory_status nus_x86_64_copy_to_user(
    const nus_x86_64_user_memory *, uint64_t user_destination,
    const void *kernel_source, size_t length);
#ifdef __cplusplus
}
#endif
#endif
