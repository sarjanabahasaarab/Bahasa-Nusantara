/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_MMIO_VIRTUAL_ADDRESS_H
#define NUSANTARA_X86_64_MMIO_VIRTUAL_ADDRESS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_MMIO_VA_PAGE_SIZE UINT64_C(4096)
#define NUS_MMIO_VA_MAX_RESERVATIONS 128u
#define NUS_MMIO_VA_CANONICAL_LOW_MAX UINT64_C(0x00007FFFFFFFFFFF)
#define NUS_MMIO_VA_STATE_MAGIC UINT32_C(0x4E564152)

typedef int (*nus_mmio_va_lock_fn)(void *context);
typedef void (*nus_mmio_va_unlock_fn)(void *context);

typedef struct nus_mmio_va_reservation {
    uint64_t base;
    uint64_t size;
    uint32_t generation;
    uint8_t active;
} nus_mmio_va_reservation;

typedef struct nus_mmio_va_handle {
    uint64_t base;
    uint64_t size;
    uint32_t generation;
    uint16_t slot;
} nus_mmio_va_handle;

typedef struct nus_mmio_va_manager {
    uint64_t arena_base;
    uint64_t arena_size;
    uint32_t generation;
    uint32_t magic;
    void *lock_context;
    nus_mmio_va_lock_fn lock;
    nus_mmio_va_unlock_fn unlock;
    nus_mmio_va_reservation reservations[NUS_MMIO_VA_MAX_RESERVATIONS];
} nus_mmio_va_manager;

typedef enum nus_mmio_va_status {
    NUS_MMIO_VA_OK = 0,
    NUS_MMIO_VA_INVALID_ARGUMENT = -1,
    NUS_MMIO_VA_ALREADY_INITIALIZED = -2,
    NUS_MMIO_VA_LOCK_FAILURE = -3,
    NUS_MMIO_VA_NO_SPACE = -4,
    NUS_MMIO_VA_INVALID_HANDLE = -5,
    NUS_MMIO_VA_CORRUPT_STATE = -6
} nus_mmio_va_status;

/*
 * The platform must choose an arena that excludes the kernel image, stacks,
 * direct map, firmware/runtime regions and every other virtual allocation.
 * This module deliberately does not invent a kernel virtual-address layout.
 * Both lock callbacks are mandatory: reservations are shared kernel state.
 * Caller supplies zero-initialized manager storage.
 */
int nus_mmio_va_manager_init(
    nus_mmio_va_manager *manager,
    uint64_t arena_base,
    uint64_t arena_size,
    void *lock_context,
    nus_mmio_va_lock_fn lock,
    nus_mmio_va_unlock_fn unlock);

/* First-fit page reservation. alignment must be a power of two >= 4 KiB. */
int nus_mmio_va_reserve(
    nus_mmio_va_manager *manager,
    uint64_t size,
    uint64_t alignment,
    nus_mmio_va_handle *handle);

/* Releases only the exact live reservation represented by this handle. */
int nus_mmio_va_release(
    nus_mmio_va_manager *manager,
    const nus_mmio_va_handle *handle);

#ifdef __cplusplus
}
#endif
#endif
