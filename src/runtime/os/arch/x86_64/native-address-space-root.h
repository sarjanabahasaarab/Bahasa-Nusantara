/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_ADDRESS_SPACE_ROOT_H
#define NUSANTARA_X86_64_NATIVE_ADDRESS_SPACE_ROOT_H
#include <stdint.h>
#include "x86-page-table.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct nus_x86_64_native_root_manager {
 const nus_x86_64_page_table_ops *ops;
 uint64_t kernel_template_pml4, active_root, active_id, pending_release_root;
 uint8_t physical_address_bits, initialized;
} nus_x86_64_native_root_manager;
int nus_x86_64_native_root_manager_init(nus_x86_64_native_root_manager *,
 const nus_x86_64_page_table_ops *, uint64_t, uint8_t);
int nus_x86_64_native_root_create(void *, uint64_t, uint64_t *);
int nus_x86_64_native_root_destroy(void *, uint64_t, uint64_t);
#ifdef __cplusplus
}
#endif
#endif
