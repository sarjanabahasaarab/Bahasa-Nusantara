/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_USER_PAGE_VALIDATION_H
#define NUSANTARA_X86_64_NATIVE_USER_PAGE_VALIDATION_H
#include <stddef.h>
#include <stdint.h>
#include "x86-page-table.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum nus_x86_64_user_page_status {
    NUS_X86_64_USER_PAGE_OK = 0,
    NUS_X86_64_USER_PAGE_INVALID_ARGUMENT,
    NUS_X86_64_USER_PAGE_RANGE_INVALID,
    NUS_X86_64_USER_PAGE_NOT_PRESENT,
    NUS_X86_64_USER_PAGE_SUPERVISOR,
    NUS_X86_64_USER_PAGE_READ_ONLY,
    NUS_X86_64_USER_PAGE_BACKEND_FAILURE
} nus_x86_64_user_page_status;
/*
 * Walks the supplied process PML4 using the existing page-table physical
 * resolver. Every 4 KiB page touched by [address,address+length) is checked.
 * Effective U/S and R/W permissions are the AND of all levels. NX is not
 * relevant to data reads/writes. Caller must serialize address-space mutation
 * and retain its lifetime for the entire walk and subsequent copy operation.
 */
nus_x86_64_user_page_status nus_x86_64_validate_user_range(
    const nus_x86_64_page_table_ops *ops, uint64_t pml4_physical,
    uint8_t physical_address_bits, uint64_t address, size_t length,
    uint8_t require_write);
#ifdef __cplusplus
}
#endif
#endif
