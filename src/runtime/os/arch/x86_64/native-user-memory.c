/* SPDX-License-Identifier: Apache-2.0 */
#include "native-user-memory.h"

#define NUS_X86_64_USER_TOP UINT64_C(0x0000800000000000)

static int valid_user_range(uint64_t address, size_t length) {
    uint64_t end;
    if (length == 0u) return 1;
    if (address == 0u || address >= NUS_X86_64_USER_TOP) return 0;
    if ((uint64_t)length > UINT64_MAX - address) return 0;
    end = address + (uint64_t)length;
    return end > address && end <= NUS_X86_64_USER_TOP;
}

int nus_x86_64_user_memory_init(nus_x86_64_user_memory *memory,
                                const nus_x86_64_user_memory_ops *ops) {
    if (memory == 0 || ops == 0 || ops->validate == 0 ||
        ops->copy_from_user == 0 || ops->copy_to_user == 0) return -1;
    memory->ops = ops;
    memory->initialized = 1u;
    return 0;
}

nus_x86_64_user_memory_status nus_x86_64_copy_from_user(
    const nus_x86_64_user_memory *memory, void *destination,
    uint64_t source, size_t length) {
    if (memory == 0 || memory->initialized != 1u || memory->ops == 0 ||
        (length != 0u && destination == 0))
        return NUS_X86_64_USER_MEMORY_INVALID_ARGUMENT;
    if (length == 0u) return NUS_X86_64_USER_MEMORY_OK;
    if (length > NUS_X86_64_USER_COPY_MAX_BYTES)
        return NUS_X86_64_USER_MEMORY_TOO_LARGE;
    if (!valid_user_range(source, length))
        return NUS_X86_64_USER_MEMORY_RANGE_INVALID;
    if (memory->ops->validate(memory->ops->context, source, length,
                              NUS_X86_64_USER_READ) != 0)
        return NUS_X86_64_USER_MEMORY_DENIED;
    if (memory->ops->copy_from_user(memory->ops->context, destination,
                                    source, length) != 0)
        return NUS_X86_64_USER_MEMORY_FAULT;
    return NUS_X86_64_USER_MEMORY_OK;
}

nus_x86_64_user_memory_status nus_x86_64_copy_to_user(
    const nus_x86_64_user_memory *memory, uint64_t destination,
    const void *source, size_t length) {
    if (memory == 0 || memory->initialized != 1u || memory->ops == 0 ||
        (length != 0u && source == 0))
        return NUS_X86_64_USER_MEMORY_INVALID_ARGUMENT;
    if (length == 0u) return NUS_X86_64_USER_MEMORY_OK;
    if (length > NUS_X86_64_USER_COPY_MAX_BYTES)
        return NUS_X86_64_USER_MEMORY_TOO_LARGE;
    if (!valid_user_range(destination, length))
        return NUS_X86_64_USER_MEMORY_RANGE_INVALID;
    if (memory->ops->validate(memory->ops->context, destination, length,
                              NUS_X86_64_USER_WRITE) != 0)
        return NUS_X86_64_USER_MEMORY_DENIED;
    if (memory->ops->copy_to_user(memory->ops->context, destination,
                                  source, length) != 0)
        return NUS_X86_64_USER_MEMORY_FAULT;
    return NUS_X86_64_USER_MEMORY_OK;
}
