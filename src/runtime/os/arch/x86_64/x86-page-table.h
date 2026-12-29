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
    int (*table_pointer)(void *, uint64_t, uint64_t **);
    int (*allocate_table)(void *, uint64_t *, uint64_t **);
    int (*release_table)(void *, uint64_t);
    void (*invalidate_page)(void *, uint64_t);
    /* Optional paired guard callbacks. If supplied, they bracket the whole
     * map/unmap transaction, including rollback and page invalidation. */
    int (*acquire_mutation_guard)(void *);
    void (*release_mutation_guard)(void *);
    /* Optional synchronous barrier. Return 0 only after every CPU that can
     * use this address space has invalidated virtual_address. On failure,
     * callers retain all page-table frames that may be cached remotely. */
    int (*invalidate_page_sync)(void *, uint64_t);
} nus_x86_64_page_table_ops;
typedef enum nus_x86_64_page_table_status {
    NUS_X86_64_PT_OK = 0, NUS_X86_64_PT_INVALID_ARGUMENT = -1,
    NUS_X86_64_PT_NON_CANONICAL = -2, NUS_X86_64_PT_BACKEND_FAILURE = -3,
    NUS_X86_64_PT_ALREADY_MAPPED = -4, NUS_X86_64_PT_NOT_MAPPED = -5,
    NUS_X86_64_PT_CONFLICT = -6, NUS_X86_64_PT_CLEANUP_FAILURE = -7,
    NUS_X86_64_PT_TLB_FAILURE = -8
} nus_x86_64_page_table_status;
int nus_x86_64_pt_map_mmio_page(const nus_x86_64_page_table_ops *,
    uint64_t, uint64_t, uint64_t, uint8_t);
/* Unmap prunes empty intermediate tables. Guard callbacks, when supplied,
 * serialize the complete transaction. Without them the caller must serialize
 * edits to this address space. If invalidate_page_sync is supplied, a failed
 * barrier restores the mapping/link and never releases affected table frames.
 * The legacy invalidate_page callback is local-only and does not prove SMP
 * safety. */
int nus_x86_64_pt_unmap_mmio_page(const nus_x86_64_page_table_ops *,
    uint64_t, uint64_t, uint64_t, uint8_t);
/* Normal cached supervisor RW/NX mapping for kernel stacks. USER, PWT, and
 * PCD are clear; the caller owns the physical data frame. */
/* Return PT_OK only when the address has no present 4 KiB or large-page mapping. */
int nus_x86_64_pt_check_page_unmapped(const nus_x86_64_page_table_ops *,
    uint64_t, uint64_t, uint8_t);
int nus_x86_64_pt_map_kernel_stack_page(const nus_x86_64_page_table_ops *,
    uint64_t, uint64_t, uint64_t, uint8_t);
int nus_x86_64_pt_unmap_kernel_stack_page(const nus_x86_64_page_table_ops *,
    uint64_t, uint64_t, uint64_t, uint8_t);
/* Map one user page. writable+executable is rejected. Executable pages are
 * read-only; non-executable pages are NX. The caller owns the data frame. */
int nus_x86_64_pt_map_user_page(const nus_x86_64_page_table_ops *,
    uint64_t, uint64_t, uint64_t, uint8_t, uint8_t, uint8_t);
int nus_x86_64_pt_unmap_user_page(const nus_x86_64_page_table_ops *,
    uint64_t, uint64_t, uint64_t, uint8_t, uint8_t, uint8_t);
#ifdef __cplusplus
}
#endif
#endif
