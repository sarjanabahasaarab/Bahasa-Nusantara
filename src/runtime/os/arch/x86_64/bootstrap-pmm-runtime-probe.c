/* SPDX-License-Identifier: Apache-2.0 */
#include "x86-bootstrap-direct-map.h"
#include <stdint.h>

#ifndef NUS_X86_BOOTSTRAP_PMM_ALLOCATE_ADDRESS
#error "Native bootstrap PMM allocate entry address is required"
#endif
#ifndef NUS_X86_BOOTSTRAP_PMM_RELEASE_ADDRESS
#error "Native bootstrap PMM release entry address is required"
#endif

static void serial_text(const char *text)
{
    while (*text != '\0') {
        uint32_t budget = 100000u;
        while (budget-- != 0u) {
            uint8_t status;
            __asm__ volatile ("inb %w1, %0" : "=a"(status) : "Nd"((uint16_t)0x3FDu));
            if ((status & 0x20u) != 0u) break;
        }
        __asm__ volatile ("outb %0, %w1" : : "a"((uint8_t)*text++), "Nd"((uint16_t)0x3F8u));
    }
}


static void serial_hex64(uint64_t value)
{
    static const char digits[] = "0123456789ABCDEF";
    char buffer[16];
    unsigned int index;
    for (index = 0u; index < 16u; ++index) {
        buffer[15u - index] = digits[value & 0x0Fu];
        value >>= 4;
    }
    for (index = 0u; index < 16u; ++index) {
        uint32_t budget = 100000u;
        while (budget-- != 0u) {
            uint8_t status;
            __asm__ volatile ("inb %w1, %0" : "=a"(status) : "Nd"((uint16_t)0x3FDu));
            if ((status & 0x20u) != 0u) break;
        }
        __asm__ volatile ("outb %0, %w1" : : "a"((uint8_t)buffer[index]), "Nd"((uint16_t)0x3F8u));
    }
}

/* Phase 621: inspect the actual bootstrap PMM bitmaps through the low identity map. */
#define NUS_PHASE621_PMM_BITMAP_BASE UINT32_C(0x00279100)
#define NUS_PHASE621_PMM_ALLOCATED_BITMAP_BASE UINT32_C(0x0027A100)
#define NUS_PHASE621_PMM_LIMIT_BYTES UINT64_C(0x04000000)

static int pmm_bitmap_bit_is_set(uint32_t bitmap_base, uint32_t frame_index)
{
    volatile const uint32_t *words = (volatile const uint32_t *)(uintptr_t)bitmap_base;
    uint32_t mask = UINT32_C(1) << (frame_index & 31u);
    return (words[frame_index >> 5] & mask) != 0u;
}

static uint32_t pmm_bitmap_count_clear(uint32_t bitmap_base)
{
    uint32_t frame;
    uint32_t count = 0u;
    for (frame = 0u; frame < UINT32_C(0x4000); ++frame)
        if (!pmm_bitmap_bit_is_set(bitmap_base, frame)) ++count;
    return count;
}

static uint32_t pmm_bitmap_count_set(uint32_t bitmap_base)
{
    uint32_t frame;
    uint32_t count = 0u;
    for (frame = 0u; frame < UINT32_C(0x4000); ++frame)
        if (pmm_bitmap_bit_is_set(bitmap_base, frame)) ++count;
    return count;
}

static int trace_direct_map_resolve(void *context, uint64_t physical, uint64_t **entries)
{
    serial_text("NUSANTARA_MMIO_RESOLVE_BEGIN\r\n");
    serial_text("NUSANTARA_MMIO_RESOLVE_PHYSICAL=");
    serial_hex64(physical);
    serial_text("\r\n");
    int status = nus_x86_64_bootstrap_direct_map_resolve(context, physical, entries);
    serial_text("NUSANTARA_MMIO_RESOLVE_STATUS=");
    serial_hex64((uint64_t)(int64_t)status);
    serial_text("\r\n");
    if (status == 0 && entries != 0 && *entries != 0) {
        serial_text("NUSANTARA_MMIO_RESOLVE_ALIAS=");
        serial_hex64((uint64_t)(uintptr_t)*entries);
        serial_text("\r\n");
    }
    return status;
}

static void invalidate_local_page(void *context, uint64_t virtual_address)
{
    (void)context;
    __asm__ volatile ("invlpg (%0)" : : "r"((uintptr_t)virtual_address) : "memory");
}

typedef struct mmio_probe_trace {
    void *backend_context;
    int (*table_pointer)(void *, uint64_t, uint64_t **);
    int (*allocate_table)(void *, uint64_t *, uint64_t **);
    int (*release_table)(void *, uint64_t);
    void (*invalidate_page)(void *, uint64_t);
    int (*invalidate_page_sync)(void *, uint64_t);
} mmio_probe_trace;

static int trace_table_pointer(void *opaque, uint64_t physical, uint64_t **entries)
{
    mmio_probe_trace *t = (mmio_probe_trace *)opaque;
    serial_text("NUSANTARA_MMIO_TABLE_POINTER_BEGIN\r\n");
    int status = t->table_pointer(t->backend_context, physical, entries);
    serial_text(status == 0 ? "NUSANTARA_MMIO_TABLE_POINTER_OK\r\n" :
                              "NUSANTARA_MMIO_TABLE_POINTER_FAIL\r\n");
    return status;
}

static int trace_allocate_table(void *opaque, uint64_t *physical, uint64_t **entries)
{
    mmio_probe_trace *t = (mmio_probe_trace *)opaque;
    serial_text("NUSANTARA_MMIO_ALLOCATE_TABLE_BEGIN\r\n");
    int status = t->allocate_table(t->backend_context, physical, entries);
    serial_text(status == 0 ? "NUSANTARA_MMIO_ALLOCATE_TABLE_OK\r\n" :
                              "NUSANTARA_MMIO_ALLOCATE_TABLE_FAIL\r\n");
    return status;
}

static int trace_release_table(void *opaque, uint64_t physical)
{
    mmio_probe_trace *t = (mmio_probe_trace *)opaque;
    return t->release_table(t->backend_context, physical);
}

static void trace_invalidate_page(void *opaque, uint64_t address)
{
    mmio_probe_trace *t = (mmio_probe_trace *)opaque;
    serial_text("NUSANTARA_MMIO_INVALIDATE_BEGIN\r\n");
    t->invalidate_page(t->backend_context, address);
    serial_text("NUSANTARA_MMIO_INVALIDATE_DONE\r\n");
}

static int trace_invalidate_page_sync(void *opaque, uint64_t address)
{
    mmio_probe_trace *t = (mmio_probe_trace *)opaque;
    serial_text("NUSANTARA_MMIO_INVALIDATE_SYNC_BEGIN\r\n");
    if (t->invalidate_page_sync == 0) return -1;
    {
        int status = t->invalidate_page_sync(t->backend_context, address);
        serial_text(status == 0 ? "NUSANTARA_MMIO_INVALIDATE_SYNC_DONE\r\n" :
                                  "NUSANTARA_MMIO_INVALIDATE_SYNC_FAIL\r\n");
        return status;
    }
}

/*
 * BSP-only runtime probe. Stage sentinels deliberately bracket every callback
 * so a QEMU fault/hang is distinguishable from a normal error return.
 */
int nusantara_kernel_native_bootstrap_pmm_probe(void)
{
    nus_x86_64_bootstrap_direct_map direct_map = { 0u, 0u };
    nus_x86_64_bootstrap_pmm_page_table backend = { 0 };
    nus_x86_64_page_table_ops ops = { 0 };
    nus_x86_64_bootstrap_pmm_allocate_fn allocate =
        (nus_x86_64_bootstrap_pmm_allocate_fn)(uintptr_t)
            NUS_X86_BOOTSTRAP_PMM_ALLOCATE_ADDRESS;
    nus_x86_64_bootstrap_pmm_release_fn release =
        (nus_x86_64_bootstrap_pmm_release_fn)(uintptr_t)
            NUS_X86_BOOTSTRAP_PMM_RELEASE_ADDRESS;
    uint64_t physical = 0u;
    uint64_t *entries = 0;
    volatile const uint32_t *free_frame_counter =
        (volatile const uint32_t *)(uintptr_t)UINT32_C(0x00279000);
    uint32_t free_frames_before = 0u;
    uint32_t bitmap_free_before = 0u;
    uint32_t bitmap_free_after = 0u;
    uint32_t allocated_before = 0u;
    uint32_t allocated_after = 0u;
    uint32_t free_frames_after_alloc = 0u;

    serial_text("NUSANTARA_PMM_PROBE_BEGIN\r\n");
    free_frames_before = *free_frame_counter;
    bitmap_free_before = pmm_bitmap_count_clear(NUS_PHASE621_PMM_BITMAP_BASE);
    allocated_before = pmm_bitmap_count_set(NUS_PHASE621_PMM_ALLOCATED_BITMAP_BASE);
    serial_text("NUSANTARA_PMM_FREE_COUNT_BEFORE=");
    serial_hex64((uint64_t)free_frames_before);
    serial_text("\r\n");
    serial_text("NUSANTARA_PMM_BITMAP_FREE_BEFORE=");
    serial_hex64((uint64_t)bitmap_free_before);
    serial_text("\\r\\n");
    /* Validate conservation as a delta: the counter tracks admitted frames,
     * while the bitmap also includes conservatively initialized slots. */
    if (nus_x86_64_bootstrap_direct_map_init(&direct_map) != 0)
        return -1;
    serial_text("NUSANTARA_PMM_DIRECT_MAP_INIT_OK\r\n");
    if (nus_x86_64_bootstrap_pmm_page_table_init(
            &backend, allocate, release,
            trace_direct_map_resolve, &direct_map,
            invalidate_local_page, 0, &ops) != 0)
        return -2;
    serial_text("NUSANTARA_PMM_ADAPTER_INIT_OK\r\n");
    if (ops.allocate_table(ops.context, &physical, &entries) != 0)
        return -3;
    free_frames_after_alloc = *free_frame_counter;
    bitmap_free_after = pmm_bitmap_count_clear(NUS_PHASE621_PMM_BITMAP_BASE);
    allocated_after = pmm_bitmap_count_set(NUS_PHASE621_PMM_ALLOCATED_BITMAP_BASE);
    serial_text("NUSANTARA_PMM_FREE_COUNT_AFTER_ALLOC=");
    serial_hex64((uint64_t)free_frames_after_alloc);
    serial_text("\r\n");
    /* The allocator may lazily repair stale fixed-reservation bits while it
     * scans. Count changes can therefore exceed one, but exactly one new
     * ownership bit must be published and the free counter must match bitmap. */
    serial_text("NUSANTARA_PMM_BITMAP_FREE_AFTER_ALLOC=");
    serial_hex64((uint64_t)bitmap_free_after);
    serial_text("\\r\\n");
    if (free_frames_before == 0u ||
        free_frames_after_alloc >= free_frames_before ||
        bitmap_free_after >= bitmap_free_before ||
        free_frames_before - free_frames_after_alloc !=
            bitmap_free_before - bitmap_free_after ||
        allocated_after != allocated_before + 1u) {
        serial_text("NUSANTARA_PMM_FREE_COUNT_ALLOC_FAILED\\r\\n");
        return -17;
    }
    serial_text("NUSANTARA_PMM_FREE_COUNT_ALLOC_OK\r\n");
    serial_text("NUSANTARA_PMM_ALLOCATE_FRAME=");
    serial_hex64(physical);
    serial_text("\r\n");
    if (physical >= UINT64_C(0x00200000) &&
        physical < UINT64_C(0x00218000)) {
        (void)ops.release_table(ops.context, physical);
        serial_text("NUSANTARA_PMM_RESERVED_FRAME_REJECTED\r\n");
        return -13;
    }
    serial_text("NUSANTARA_PMM_ALLOCATE_OK\r\n");
    if (physical == 0u || physical >= NUS_PHASE621_PMM_LIMIT_BYTES ||
        (physical & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u || entries == 0)
        return -14;
    {
        uint32_t frame_index = (uint32_t)(physical >> 12);
        if (!pmm_bitmap_bit_is_set(NUS_PHASE621_PMM_BITMAP_BASE, frame_index) ||
            !pmm_bitmap_bit_is_set(NUS_PHASE621_PMM_ALLOCATED_BITMAP_BASE, frame_index)) {
            serial_text("NUSANTARA_PMM_LIVE_BITMAP_ALLOC_FAILED\r\n");
            return -15;
        }
    }
    if (physical == 0u || entries == 0 ||
        ((uintptr_t)entries & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u ||
        (uintptr_t)entries !=
            (uintptr_t)(direct_map.virtual_base + physical)) {
        if (physical != 0u)
            (void)ops.release_table(ops.context, physical);
        return -4;
    }
    serial_text("NUSANTARA_PMM_ALIAS_VALID_OK\r\n");
    /* Phase 623: invalid frees must not alter live ownership or free count. */
    {
        uint32_t frame_index = (uint32_t)(physical >> 12);
        uint32_t count_before_rejections = *free_frame_counter;
        if (ops.release_table(ops.context, physical + 1u) == 0 ||
            *free_frame_counter != count_before_rejections ||
            !pmm_bitmap_bit_is_set(NUS_PHASE621_PMM_BITMAP_BASE, frame_index) ||
            !pmm_bitmap_bit_is_set(NUS_PHASE621_PMM_ALLOCATED_BITMAP_BASE, frame_index)) {
            serial_text("NUSANTARA_PMM_UNALIGNED_FREE_REJECTION_FAILED\r\n");
            return -19;
        }
        serial_text("NUSANTARA_PMM_UNALIGNED_FREE_REJECTED_OK\r\n");
        if (ops.release_table(ops.context, UINT64_C(0x00201000)) == 0 ||
            *free_frame_counter != count_before_rejections ||
            !pmm_bitmap_bit_is_set(NUS_PHASE621_PMM_BITMAP_BASE, frame_index) ||
            !pmm_bitmap_bit_is_set(NUS_PHASE621_PMM_ALLOCATED_BITMAP_BASE, frame_index)) {
            serial_text("NUSANTARA_PMM_RESERVED_FREE_REJECTION_FAILED\r\n");
            return -20;
        }
        serial_text("NUSANTARA_PMM_RESERVED_FREE_REJECTED_OK\r\n");
    }
    if (entries[0] != 0u || entries[NUS_X86_64_PT_ENTRIES - 1u] != 0u) {
        (void)ops.release_table(ops.context, physical);
        return -5;
    }
    serial_text("NUSANTARA_PMM_ZERO_CHECK_OK\r\n");
    if (ops.release_table(ops.context, physical) != 0)
        return -6;
    serial_text("NUSANTARA_PMM_RELEASE_OK\r\n");
    bitmap_free_before = pmm_bitmap_count_clear(NUS_PHASE621_PMM_BITMAP_BASE);
    if (*free_frame_counter != free_frames_after_alloc + 1u ||
        bitmap_free_before != bitmap_free_after + 1u ||
        pmm_bitmap_count_set(NUS_PHASE621_PMM_ALLOCATED_BITMAP_BASE) + 1u !=
            allocated_after) {
        serial_text("NUSANTARA_PMM_FREE_COUNT_RELEASE_FAILED\\r\\n");
        return -18;
    }
    serial_text("NUSANTARA_PMM_FREE_COUNT_RESTORED_OK\r\n");
    {
        uint32_t frame_index = (uint32_t)(physical >> 12);
        if (pmm_bitmap_bit_is_set(NUS_PHASE621_PMM_BITMAP_BASE, frame_index) ||
            pmm_bitmap_bit_is_set(NUS_PHASE621_PMM_ALLOCATED_BITMAP_BASE, frame_index)) {
            serial_text("NUSANTARA_PMM_LIVE_BITMAP_RELEASE_FAILED\r\n");
            return -16;
        }
    }
    serial_text("NUSANTARA_PMM_LIVE_BITMAP_ALLOC_FREE_OK\r\n");
    /* Phase 600: exercise the active PML4 with a temporary supervisor MMIO
     * mapping in an unused canonical slot. Never dereference the test VA. */
    {
        uint64_t cr3 = 0u;
        uint64_t root_physical;
        uint64_t target_physical = 0u;
        uint64_t *target_entries = 0;
        const uint64_t test_virtual = NUS_X86_64_VA_PCI_MMIO_BASE;

        __asm__ volatile ("mov %%cr3, %0" : "=r"(cr3) : : "memory");
        root_physical = cr3 & NUS_X86_64_PTE_ADDRESS_MASK;
        serial_text("NUSANTARA_PMM_ACTIVE_CR3_READ_OK\r\n");

        if (ops.allocate_table(ops.context, &target_physical, &target_entries) != 0 ||
            target_physical == 0u || target_entries == 0)
            return -7;
        serial_text("NUSANTARA_MMIO_TEST_FRAME_ALLOCATED\r\n");

        {
            uint64_t *root_entries = 0;
            const unsigned int root_index =
                (unsigned int)((test_virtual >> 39) & 0x1FFu);
            int map_status;
            mmio_probe_trace trace;
            int root_pointer_status;
            serial_text("NUSANTARA_MMIO_MAP_BEGIN\r\n");
            serial_text("NUSANTARA_MMIO_CR3_ROOT_PHYSICAL=");
            serial_hex64(root_physical);
            serial_text("\r\n");
            serial_text("NUSANTARA_MMIO_ROOT_RESOLVE_BEGIN\r\n");
            root_pointer_status = ops.table_pointer(
                ops.context, root_physical, &root_entries);
            serial_text("NUSANTARA_MMIO_ROOT_RESOLVE_STATUS=");
            serial_hex64((uint64_t)(int64_t)root_pointer_status);
            serial_text("\r\n");
            if (root_pointer_status != 0 || root_entries == 0)
                return -12;
            serial_text("NUSANTARA_MMIO_ROOT_ALIAS=");
            serial_hex64((uint64_t)(uintptr_t)root_entries);
            serial_text("\r\n");
            serial_text("NUSANTARA_MMIO_PML4_SLOT_BEFORE=");
            serial_hex64(root_entries[root_index]);
            serial_text("\r\n");
            trace.backend_context = ops.context;
            trace.table_pointer = ops.table_pointer;
            trace.allocate_table = ops.allocate_table;
            trace.release_table = ops.release_table;
            trace.invalidate_page = ops.invalidate_page;
            trace.invalidate_page_sync = ops.invalidate_page_sync;
            ops.context = &trace;
            ops.table_pointer = trace_table_pointer;
            ops.allocate_table = trace_allocate_table;
            ops.release_table = trace_release_table;
            ops.invalidate_page = trace_invalidate_page;
            ops.invalidate_page_sync = trace_invalidate_page_sync;
            map_status = nus_x86_64_pt_map_mmio_page(
                &ops, root_physical, test_virtual, target_physical, 52u);
            serial_text("NUSANTARA_MMIO_MAP_STATUS=");
            serial_hex64((uint64_t)(int64_t)map_status);
            serial_text("\r\n");
            if (map_status != NUS_X86_64_PT_OK) {
                if (ops.release_table(ops.context, target_physical) != 0)
                    return -8;
                return -9;
            }
        }
        serial_text("NUSANTARA_MMIO_LIVE_PML4_MAP_OK\r\n");

        if (nus_x86_64_pt_unmap_mmio_page(
                &ops, root_physical, test_virtual, target_physical, 52u) !=
            NUS_X86_64_PT_OK)
            return -10;
        serial_text("NUSANTARA_MMIO_LIVE_PML4_UNMAP_OK\r\n");

        if (ops.release_table(ops.context, target_physical) != 0)
            return -11;
        serial_text("NUSANTARA_MMIO_TEST_FRAME_RELEASE_OK\r\n");
    }
    return 0;
}
