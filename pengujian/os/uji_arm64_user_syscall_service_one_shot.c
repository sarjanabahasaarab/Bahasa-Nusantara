/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "user-syscall.h"

typedef struct probe {
    uintptr_t expected_address;
    size_t expected_length;
    unsigned validate_calls;
    unsigned write_calls;
} probe_t;

static int validate_user_range(void *context, uintptr_t address, size_t length)
{
    probe_t *probe = (probe_t *)context;
    ++probe->validate_calls;
    return address == probe->expected_address &&
           length == probe->expected_length;
}

static int64_t write_user(void *context, uintptr_t address, size_t length)
{
    probe_t *probe = (probe_t *)context;
    assert(address == probe->expected_address);
    assert(length == probe->expected_length);
    ++probe->write_calls;
    return (int64_t)length;
}

static int64_t exit_user(void *context, int status)
{
    (void)context;
    return (int64_t)status;
}

static int64_t yield_user(void *context)
{
    (void)context;
    return 0;
}

int main(void)
{
    nusantara_arm64_user_syscall_service_t service = {0};
    probe_t original = {(uintptr_t)0x4000u, 3u, 0u, 0u};
    probe_t replacement = {(uintptr_t)0x5000u, 7u, 0u, 0u};
    nusantara_arm64_user_syscall_ops_t original_ops = {
        &original, validate_user_range, write_user, exit_user, yield_user, 0, 0, 0
    };
    nusantara_arm64_user_syscall_ops_t replacement_ops = {
        &replacement, validate_user_range, write_user, exit_user, yield_user, 0, 0, 0
    };
    nusantara_arm64_user_syscall_ops_t invalid_ops = {0};
    _Alignas(16) nusantara_arm64_exception_frame_t frame;

    assert(nusantara_arm64_user_syscall_service_prepare(
        &service, &invalid_ops) == 0);
    assert(service.initialized == 0u);

    assert(nusantara_arm64_user_syscall_service_prepare(
        &service, &original_ops) == 1);
    assert(service.initialized == 1u);
    assert(service.ops.context == &original);

    /* A second prepare must not replace callbacks or their context. */
    assert(nusantara_arm64_user_syscall_service_prepare(
        &service, &replacement_ops) == 0);
    assert(service.ops.context == &original);

    memset(&frame, 0, sizeof(frame));
    frame.vector = 8u;
    frame.esr_el1 = (UINT64_C(0x15) << 26) |
                    NUSANTARA_ARM64_SVC_IMMEDIATE;
    frame.x[8] = NUSANTARA_ARM64_SYSCALL_WRITE;
    frame.x[0] = (uint64_t)original.expected_address;
    frame.x[1] = (uint64_t)original.expected_length;

    assert(nusantara_arm64_user_syscall_service_handle(
        &service, &frame) == &frame);
    assert((int64_t)frame.x[0] == 3);
    assert(original.validate_calls == 1u);
    assert(original.write_calls == 1u);
    assert(replacement.validate_calls == 0u);
    assert(replacement.write_calls == 0u);

    /* GETPID is optional for generic services and fails closed when absent. */
    frame.vector = 8u;
    frame.esr_el1 = (UINT64_C(0x15) << 26) |
                    NUSANTARA_ARM64_SVC_IMMEDIATE;
    frame.x[8] = NUSANTARA_ARM64_SYSCALL_GETPID;
    assert(nusantara_arm64_user_syscall_service_handle(
        &service, &frame) == &frame);
    assert((int64_t)frame.x[0] == NUSANTARA_ARM64_SYSCALL_ENOSYS);

    frame.vector = 4u;
    assert(nusantara_arm64_user_syscall_service_handle(
        &service, &frame) == 0);

    puts("ARM64 syscall service one-shot lifecycle: PASS");
    return 0;
}
