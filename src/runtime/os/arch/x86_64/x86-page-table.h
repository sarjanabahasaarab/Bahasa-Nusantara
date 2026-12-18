#ifndef NUSANTARA_X86_64_PAGE_TABLE_H
#define NUSANTARA_X86_64_PAGE_TABLE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NUS_X86_64_PT_ENTRIES 512u
#define NUS_X86_64_PT_PAGE_SIZE UINT64_C(4096)
#define NUS_X86_64_PTE_PRESENT UINT64_C(0x001)
#define NUS_X86_64_PTE_WRITABLE UINT64_C(0x002)
#define NUS_X86_64_PTE_USER UINT64_C(0x004)
#define NUS_X86_64_PTE_PWT UINT64_C(0x008)
#define NUS_X86_64_PTE_PCD UINT64_C(0x010)
#define NUS_X86_64_PTE_LARGE UINT64_C(0x080)
#define NUS_X86_64_PTE_GLOBAL UINT64_C(0x100)
#define NUS_X86_64_PTE_NO_EXECUTE (UINT64_C(1) << 63)
#define NUS_X86_64_PTE_ADDRESS_MASK UINT64_C(0x000FFFFFFFFFF000)

typedef struct nus_x86_64_page_table_ops {
    void *context;
    /* Translate a page-table frame into a writable kernel virtual pointer. */
    int (*table_pointer)(void *context, uint64_t table_physical,
                         uint64_t **entries);
    /* Allocate one aligned, zero-filled page-table frame and return its
     * physical address and writable kernel pointer. */
    int (*allocate_table)(void *context, uint64_t *table_physical,
                          uint64_t **entries);
    /* Release a page-table frame allocated by allocate_table. */
    int (*release_table)(void *context, uint64_t table_physical);
    /* Must perform local INVLPG and any required remote TLB shootdown before
     * returning. The caller serializes page-table changes across CPUs. */
    void (*invalidate_page)(void *context, uint64_t virtual_address);
} nus_x86_64_page_table_ops;

typedef enum nus_x86_64_page_table_status {
    NUS_X86_64_PT_OK = 0,
    NUS_X86_64_PT_INVALID_ARGUMENT = -1,
    NUS_X86_64_PT_NON_CANONICAL = -2,
    NUS_X86_64_PT_BACKEND_FAILURE = -3,
    NUS_X86_64_PT_ALREADY_MAPPED = -4,
    NUS_X86_64_PT_NOT_MAPPED = -5,
    NUS_X86_64_PT_CONFLICT = -6
} nus_x86_64_page_table_status;

/* Map exactly one 4 KiB supervisor MMIO page. The mapping is writable,
 * non-executable, and uncached (PWT|PCD). User access is never enabled.
 * Missing intermediate tables are allocated transactionally. */
int nus_x86_64_pt_map_mmio_page(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical,
    uint64_t virtual_address,
    uint64_t physical_address,
    uint8_t physical_address_bits);

/* Unmap only when the leaf still points at expected_physical_address.
 * Empty intermediate tables are intentionally retained, not freed. */
int nus_x86_64_pt_unmap_mmio_page(
    const nus_x86_64_page_table_ops *ops,
    uint64_t pml4_physical,
    uint64_t virtual_address,
    uint64_t expected_physical_address,
    uint8_t physical_address_bits);

#ifdef __cplusplus
}
#endif
#endif
