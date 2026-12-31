/* SPDX-License-Identifier: Apache-2.0 */
#include "native-paged-user-copy.h"

static int valid_ops(const nus_x86_64_paged_user_copy_ops *ops) {
    return ops != 0 && ops->page_table != 0 &&
        ops->page_table->table_pointer != 0 &&
        ops->acquire_address_space != 0 &&
        ops->release_address_space != 0 &&
        ops->copy_from_user_fault_safe != 0 &&
        ops->copy_to_user_fault_safe != 0;
}

nus_x86_64_user_memory_status nus_x86_64_copy_from_user_paged(
    const nus_x86_64_paged_user_copy_ops *ops, void *destination,
    uint64_t source, size_t length) {
    nus_x86_64_user_page_status page_status;
    int transfer_status;
    if (!valid_ops(ops) || (length != 0u && destination == 0))
        return NUS_X86_64_USER_MEMORY_INVALID_ARGUMENT;
    if (length == 0u) return NUS_X86_64_USER_MEMORY_OK;
    if (length > NUS_X86_64_USER_COPY_MAX_BYTES)
        return NUS_X86_64_USER_MEMORY_TOO_LARGE;
    if (ops->acquire_address_space(ops->context) != 0)
        return NUS_X86_64_USER_MEMORY_DENIED;
    page_status = nus_x86_64_validate_user_range(
        ops->page_table, ops->pml4_physical, ops->physical_address_bits,
        source, length, 0u);
    if (page_status != NUS_X86_64_USER_PAGE_OK) {
        ops->release_address_space(ops->context);
        return page_status == NUS_X86_64_USER_PAGE_BACKEND_FAILURE
            ? NUS_X86_64_USER_MEMORY_FAULT : NUS_X86_64_USER_MEMORY_DENIED;
    }
    transfer_status = ops->copy_from_user_fault_safe(
        ops->context, destination, source, length);
    ops->release_address_space(ops->context);
    return transfer_status == 0 ? NUS_X86_64_USER_MEMORY_OK
                                : NUS_X86_64_USER_MEMORY_FAULT;
}

nus_x86_64_user_memory_status nus_x86_64_copy_to_user_paged(
    const nus_x86_64_paged_user_copy_ops *ops, uint64_t destination,
    const void *source, size_t length) {
    nus_x86_64_user_page_status page_status;
    int transfer_status;
    if (!valid_ops(ops) || (length != 0u && source == 0))
        return NUS_X86_64_USER_MEMORY_INVALID_ARGUMENT;
    if (length == 0u) return NUS_X86_64_USER_MEMORY_OK;
    if (length > NUS_X86_64_USER_COPY_MAX_BYTES)
        return NUS_X86_64_USER_MEMORY_TOO_LARGE;
    if (ops->acquire_address_space(ops->context) != 0)
        return NUS_X86_64_USER_MEMORY_DENIED;
    page_status = nus_x86_64_validate_user_range(
        ops->page_table, ops->pml4_physical, ops->physical_address_bits,
        destination, length, 1u);
    if (page_status != NUS_X86_64_USER_PAGE_OK) {
        ops->release_address_space(ops->context);
        return page_status == NUS_X86_64_USER_PAGE_BACKEND_FAILURE
            ? NUS_X86_64_USER_MEMORY_FAULT : NUS_X86_64_USER_MEMORY_DENIED;
    }
    transfer_status = ops->copy_to_user_fault_safe(
        ops->context, destination, source, length);
    ops->release_address_space(ops->context);
    return transfer_status == 0 ? NUS_X86_64_USER_MEMORY_OK
                                : NUS_X86_64_USER_MEMORY_FAULT;
}
