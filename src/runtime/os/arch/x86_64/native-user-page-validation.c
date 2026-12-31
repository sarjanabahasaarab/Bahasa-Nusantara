/* SPDX-License-Identifier: Apache-2.0 */
#include "native-user-page-validation.h"

#define USER_LIMIT UINT64_C(0x0000800000000000)
#define LARGE_1G (UINT64_C(1) << 30)
#define LARGE_2M (UINT64_C(1) << 21)

static int valid_frame(uint64_t physical, uint8_t bits) {
    if (physical == 0u || bits < 12u || bits > 52u ||
        (physical & (NUS_X86_64_PT_PAGE_SIZE - 1u)) != 0u ||
        (physical & ~NUS_X86_64_PTE_ADDRESS_MASK) != 0u)
        return 0;
    return bits == 52u || (physical >> bits) == 0u;
}

static nus_x86_64_user_page_status walk_page(
    const nus_x86_64_page_table_ops *ops, uint64_t root, uint8_t bits,
    uint64_t address, uint8_t require_write) {
    uint64_t *table = 0;
    uint64_t entry;
    unsigned int indexes[4];
    unsigned int level;
    int writable = 1;
    int user = 1;

    indexes[0] = (unsigned int)((address >> 39) & 0x1ffu);
    indexes[1] = (unsigned int)((address >> 30) & 0x1ffu);
    indexes[2] = (unsigned int)((address >> 21) & 0x1ffu);
    indexes[3] = (unsigned int)((address >> 12) & 0x1ffu);
    if (!valid_frame(root, bits) ||
        ops->table_pointer(ops->context, root, &table) != 0 || table == 0)
        return NUS_X86_64_USER_PAGE_BACKEND_FAILURE;

    for (level = 0u; level < 4u; ++level) {
        entry = table[indexes[level]];
        if ((entry & NUS_X86_64_PTE_PRESENT) == 0u)
            return NUS_X86_64_USER_PAGE_NOT_PRESENT;
        user = user && ((entry & NUS_X86_64_PTE_USER) != 0u);
        writable = writable && ((entry & NUS_X86_64_PTE_WRITABLE) != 0u);

        if (level == 3u) break;
        if ((entry & NUS_X86_64_PTE_LARGE) != 0u) {
            if (level == 1u || level == 2u) {
                if (!user) return NUS_X86_64_USER_PAGE_SUPERVISOR;
                if (require_write && !writable)
                    return NUS_X86_64_USER_PAGE_READ_ONLY;
                return NUS_X86_64_USER_PAGE_OK;
            }
            return NUS_X86_64_USER_PAGE_BACKEND_FAILURE;
        }
        {
            uint64_t child = entry & NUS_X86_64_PTE_ADDRESS_MASK;
            if (!valid_frame(child, bits) ||
                ops->table_pointer(ops->context, child, &table) != 0 ||
                table == 0)
                return NUS_X86_64_USER_PAGE_BACKEND_FAILURE;
        }
    }
    if (!user) return NUS_X86_64_USER_PAGE_SUPERVISOR;
    if (require_write && !writable) return NUS_X86_64_USER_PAGE_READ_ONLY;
    return NUS_X86_64_USER_PAGE_OK;
}

nus_x86_64_user_page_status nus_x86_64_validate_user_range(
    const nus_x86_64_page_table_ops *ops, uint64_t root, uint8_t bits,
    uint64_t address, size_t length, uint8_t require_write) {
    uint64_t end, page, last;
    nus_x86_64_user_page_status status;
    if (ops == 0 || ops->table_pointer == 0 ||
        (require_write != 0u && require_write != 1u))
        return NUS_X86_64_USER_PAGE_INVALID_ARGUMENT;
    if (length == 0u) return NUS_X86_64_USER_PAGE_OK;
    if (address == 0u || address >= USER_LIMIT ||
        (uint64_t)length > UINT64_MAX - address)
        return NUS_X86_64_USER_PAGE_RANGE_INVALID;
    end = address + (uint64_t)length;
    if (end <= address || end > USER_LIMIT)
        return NUS_X86_64_USER_PAGE_RANGE_INVALID;
    page = address & ~(NUS_X86_64_PT_PAGE_SIZE - 1u);
    last = (end - 1u) & ~(NUS_X86_64_PT_PAGE_SIZE - 1u);
    for (;;) {
        status = walk_page(ops, root, bits, page, require_write);
        if (status != NUS_X86_64_USER_PAGE_OK) return status;
        if (page == last) break;
        if (page > UINT64_MAX - NUS_X86_64_PT_PAGE_SIZE)
            return NUS_X86_64_USER_PAGE_RANGE_INVALID;
        page += NUS_X86_64_PT_PAGE_SIZE;
    }
    return NUS_X86_64_USER_PAGE_OK;
}
