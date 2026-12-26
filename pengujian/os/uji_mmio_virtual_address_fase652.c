#include "../../src/runtime/os/arch/x86_64/mmio-virtual-address.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct test_lock {
    unsigned int locks;
    unsigned int unlocks;
    int fail_lock;
} test_lock;

static int lock_fn(void *opaque)
{
    test_lock *lock = (test_lock *)opaque;
    ++lock->locks;
    return lock->fail_lock ? -1 : 0;
}

static void unlock_fn(void *opaque)
{
    ++((test_lock *)opaque)->unlocks;
}

int main(void)
{
    nus_mmio_va_manager manager;
    nus_mmio_va_handle a, b, c, forged, stale;
    test_lock lock;

    memset(&manager, 0, sizeof(manager));
    memset(&lock, 0, sizeof(lock));

    assert(nus_mmio_va_manager_init(&manager, UINT64_C(0x4000000000),
        UINT64_C(0x100000), &lock, lock_fn, unlock_fn) == NUS_MMIO_VA_OK);
    assert(nus_mmio_va_manager_init(&manager, UINT64_C(0x4000000000),
        UINT64_C(0x100000), &lock, lock_fn, unlock_fn) ==
        NUS_MMIO_VA_ALREADY_INITIALIZED);

    assert(nus_mmio_va_reserve(&manager, 0x3000u, 0x1000u, &a) ==
           NUS_MMIO_VA_OK);
    assert(a.base == UINT64_C(0x4000000000));
    assert(nus_mmio_va_reserve(&manager, 0x2000u, 0x10000u, &b) ==
           NUS_MMIO_VA_OK);
    assert(b.base == UINT64_C(0x4000000000) + 0x10000u);
    assert(nus_mmio_va_reserve(&manager, 0x1000u, 0x1000u, &c) ==
           NUS_MMIO_VA_OK);
    assert(c.base == UINT64_C(0x4000000000) + 0x3000u);

    forged = a;
    forged.size += 0x1000u;
    assert(nus_mmio_va_release(&manager, &forged) ==
           NUS_MMIO_VA_INVALID_HANDLE);
    stale = a;
    assert(nus_mmio_va_release(&manager, &a) == NUS_MMIO_VA_OK);
    assert(nus_mmio_va_release(&manager, &a) == NUS_MMIO_VA_INVALID_HANDLE);
    assert(nus_mmio_va_reserve(&manager, 0x1000u, 0x1000u, &a) ==
           NUS_MMIO_VA_OK);
    assert(a.base == UINT64_C(0x4000000000));
    assert(a.generation != stale.generation);
    assert(nus_mmio_va_release(&manager, &stale) == NUS_MMIO_VA_INVALID_HANDLE);

    assert(nus_mmio_va_reserve(&manager, 0x100000u, 0x1000u, &forged) ==
           NUS_MMIO_VA_NO_SPACE);
    assert(nus_mmio_va_reserve(&manager, 0x1001u, 0x1000u, &forged) ==
           NUS_MMIO_VA_INVALID_ARGUMENT);
    assert(nus_mmio_va_reserve(&manager, 0x1000u, 0x1800u, &forged) ==
           NUS_MMIO_VA_INVALID_ARGUMENT);
    assert(nus_mmio_va_reserve(&manager, 0x1000u, 0x1000u, 0) ==
           NUS_MMIO_VA_INVALID_ARGUMENT);

    lock.fail_lock = 1;
    assert(nus_mmio_va_reserve(&manager, 0x1000u, 0x1000u, &forged) ==
           NUS_MMIO_VA_LOCK_FAILURE);
    lock.fail_lock = 0;

    assert(nus_mmio_va_release(&manager, &a) == NUS_MMIO_VA_OK);
    assert(nus_mmio_va_release(&manager, &b) == NUS_MMIO_VA_OK);
    assert(nus_mmio_va_release(&manager, &c) == NUS_MMIO_VA_OK);
    assert(lock.locks == lock.unlocks + 1u); /* failed lock has no unlock */

    memset(&manager, 0, sizeof(manager));
    assert(nus_mmio_va_manager_init(&manager, UINT64_C(0x00007FFFFFFFE000),
        0x2000u, &lock, lock_fn, unlock_fn) == NUS_MMIO_VA_OK);
    assert(nus_mmio_va_reserve(&manager, 0x3000u, 0x1000u, &a) ==
           NUS_MMIO_VA_NO_SPACE);
    assert(nus_mmio_va_reserve(&manager, 0x1000u, 0x1000u, &a) ==
           NUS_MMIO_VA_OK);
    assert(a.base == UINT64_C(0x00007FFFFFFFE000));
    assert(nus_mmio_va_release(&manager, &a) == NUS_MMIO_VA_OK);

    memset(&manager, 0, sizeof(manager));
    assert(nus_mmio_va_manager_init(&manager, UINT64_C(0xFFFF800000000000),
        0x1000u, &lock, lock_fn, unlock_fn) == NUS_MMIO_VA_OK);
    assert(nus_mmio_va_reserve(&manager, 0x1000u, 0x1000u, &a) ==
           NUS_MMIO_VA_OK);
    assert(a.base == UINT64_C(0xFFFF800000000000));
    assert(nus_mmio_va_release(&manager, &a) == NUS_MMIO_VA_OK);

    memset(&manager, 0, sizeof(manager));
    assert(nus_mmio_va_manager_init(&manager, UINT64_C(0x0000800000000000),
        0x1000u, &lock, lock_fn, unlock_fn) == NUS_MMIO_VA_INVALID_ARGUMENT);
    assert(nus_mmio_va_manager_init(&manager, UINT64_C(0xFFFF700000000000),
        UINT64_C(0x200000000000), &lock, lock_fn, unlock_fn) ==
        NUS_MMIO_VA_INVALID_ARGUMENT);
    assert(nus_mmio_va_manager_init(&manager, UINT64_C(0x4000000001),
        0x1000u, &lock, lock_fn, unlock_fn) == NUS_MMIO_VA_INVALID_ARGUMENT);
    assert(nus_mmio_va_manager_init(&manager, UINT64_C(0x4000000000),
        0u, &lock, lock_fn, unlock_fn) == NUS_MMIO_VA_INVALID_ARGUMENT);

    puts("[LULUS] Phase 652 MMIO virtual address reservation");
    return 0;
}
