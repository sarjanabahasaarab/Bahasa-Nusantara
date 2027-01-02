/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "native-syscall-entry-frame.h"

int main(void) {
    nus_x86_64_syscall_entry_frame_t source = {
        UINT64_C(0x2222), UINT64_C(0x3333),
        UINT64_C(0x202), UINT64_C(0x401000)
    };
    nus_x86_64_syscall_entry_frame_t snapshot = {0};
    _Alignas(8) unsigned char unaligned_source[sizeof(source) + 8u] = {0};
    _Alignas(8) unsigned char unaligned_snapshot[sizeof(snapshot) + 8u] = {0};
    nus_x86_64_syscall_entry_frame_t *bad_source =
        (nus_x86_64_syscall_entry_frame_t *)(void *)(unaligned_source + 1u);
    nus_x86_64_syscall_entry_frame_t *bad_snapshot =
        (nus_x86_64_syscall_entry_frame_t *)(void *)(unaligned_snapshot + 1u);

    assert(sizeof(source) == 32u);
    assert(offsetof(nus_x86_64_syscall_entry_frame_t, saved_rdx) == 0u);
    assert(offsetof(nus_x86_64_syscall_entry_frame_t, saved_rbx) == 8u);
    assert(offsetof(nus_x86_64_syscall_entry_frame_t, user_rflags) == 16u);
    assert(offsetof(nus_x86_64_syscall_entry_frame_t, user_rip) == 24u);

    assert(nus_x86_64_syscall_entry_frame_capture(&source, 0x700000u,
        &snapshot) == NUS_X86_64_ENTRY_FRAME_OK);
    assert(snapshot.saved_rdx == source.saved_rdx);
    assert(snapshot.saved_rbx == source.saved_rbx);
    assert(snapshot.user_rflags == source.user_rflags);
    assert(snapshot.user_rip == source.user_rip);

    /* Rejected captures must leave the caller's snapshot byte-for-byte intact. */
    {
        nus_x86_64_syscall_entry_frame_t before;
        snapshot.saved_rdx = UINT64_C(0xaaaaaaaaaaaaaaaa);
        snapshot.saved_rbx = UINT64_C(0xbbbbbbbbbbbbbbbb);
        snapshot.user_rflags = UINT64_C(0xcccccccccccccccc);
        snapshot.user_rip = UINT64_C(0xdddddddddddddddd);
        before = snapshot;
        assert(nus_x86_64_syscall_entry_frame_capture(&source, 0u,
            &snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE);
        assert(memcmp(&snapshot, &before, sizeof(snapshot)) == 0);
        source.user_rip = NUS_X86_64_SYSCALL_USER_LIMIT;
        assert(nus_x86_64_syscall_entry_frame_capture(&source, 0x700000u,
            &snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE);
        assert(memcmp(&snapshot, &before, sizeof(snapshot)) == 0);
        source.user_rip = 0x401000u;
        assert(nus_x86_64_syscall_entry_frame_capture(bad_source, 0x700000u,
            &snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT);
        assert(memcmp(&snapshot, &before, sizeof(snapshot)) == 0);
        assert(nus_x86_64_syscall_entry_frame_capture(&source, 0x700000u,
            bad_snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT);
        assert(memcmp(&snapshot, &before, sizeof(snapshot)) == 0);
    }

    /* Exact source/destination aliasing is explicitly supported. */
    {
        nus_x86_64_syscall_entry_frame_t alias = source;
        assert(nus_x86_64_syscall_entry_frame_capture(&alias, 0x700000u,
            &alias) == NUS_X86_64_ENTRY_FRAME_OK);
        assert(memcmp(&alias, &source, sizeof(alias)) == 0);
    }

    /* Partial overlap in either direction must be rejected without writes. */
    {
        _Alignas(8) unsigned char overlap[sizeof(source) + sizeof(snapshot)] = {0};
        nus_x86_64_syscall_entry_frame_t before;

        memcpy(overlap, &source, sizeof(source));
        memcpy(&before, overlap + sizeof(uint64_t), sizeof(before));
        assert(nus_x86_64_syscall_entry_frame_capture(
            (const nus_x86_64_syscall_entry_frame_t *)(const void *)overlap,
            0x700000u,
            (nus_x86_64_syscall_entry_frame_t *)(void *)(overlap + sizeof(uint64_t)))
            == NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT);
        assert(memcmp(overlap + sizeof(uint64_t), &before, sizeof(before)) == 0);

        memcpy(overlap, &source, sizeof(source));
        memcpy(&before, overlap + sizeof(uint64_t), sizeof(before));
        assert(nus_x86_64_syscall_entry_frame_capture(
            (const nus_x86_64_syscall_entry_frame_t *)(const void *)(overlap + sizeof(uint64_t)),
            0x700000u,
            (nus_x86_64_syscall_entry_frame_t *)(void *)overlap)
            == NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT);
        assert(memcmp(overlap + sizeof(uint64_t), &before, sizeof(before)) == 0);
    }

    /* Both user addresses must be inside the supported lower user range. */
    assert(nus_x86_64_syscall_entry_frame_capture(&source,
        NUS_X86_64_SYSCALL_USER_MIN, &snapshot) == NUS_X86_64_ENTRY_FRAME_OK);
    assert(nus_x86_64_syscall_entry_frame_capture(&source,
        NUS_X86_64_SYSCALL_USER_LIMIT - 1u, &snapshot) ==
        NUS_X86_64_ENTRY_FRAME_OK);
    assert(nus_x86_64_syscall_entry_frame_capture(&source, 0u,
        &snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE);
    assert(nus_x86_64_syscall_entry_frame_capture(&source,
        NUS_X86_64_SYSCALL_USER_MIN - 1u, &snapshot) ==
        NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE);
    assert(nus_x86_64_syscall_entry_frame_capture(&source,
        NUS_X86_64_SYSCALL_USER_LIMIT, &snapshot) ==
        NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE);

    source.user_rip = NUS_X86_64_SYSCALL_USER_MIN - 1u;
    assert(nus_x86_64_syscall_entry_frame_capture(&source, 0x700000u,
        &snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE);
    source.user_rip = NUS_X86_64_SYSCALL_USER_LIMIT;
    assert(nus_x86_64_syscall_entry_frame_capture(&source, 0x700000u,
        &snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_USER_STATE);

    assert(nus_x86_64_syscall_entry_frame_capture(NULL, 0x700000u,
        &snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT);
    assert(nus_x86_64_syscall_entry_frame_capture(&source, 0x700000u,
        NULL) == NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT);
    assert(nus_x86_64_syscall_entry_frame_capture(bad_source, 0x700000u,
        &snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT);
    assert(nus_x86_64_syscall_entry_frame_capture(&source, 0x700000u,
        bad_snapshot) == NUS_X86_64_ENTRY_FRAME_INVALID_ARGUMENT);
    return 0;
}
