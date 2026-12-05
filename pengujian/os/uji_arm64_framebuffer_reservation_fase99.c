/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-reservation.h"

int main(void)
{
    nusantara_os_memory_extent_t reservation = { 1u, 2u };
    nusantara_os_memory_extent_t extras[2] = {{0u, 0u}, {0u, 0u}};
    size_t count = 0u;
    assert(nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x800123), UINT64_C(0x1f00), UINT64_C(4096), &reservation));
    assert(reservation.base == UINT64_C(0x800000));
    assert(reservation.length == UINT64_C(0x3000));
    assert(nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x900000), UINT64_C(0x2000), UINT64_C(4096), &reservation));
    assert(reservation.base == UINT64_C(0x900000));
    assert(reservation.length == UINT64_C(0x2000));
    assert(!nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x900000), 0u, UINT64_C(4096), &reservation));
    assert(reservation.base == 0u && reservation.length == 0u);
    assert(!nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x900000), UINT64_C(0x1000), UINT64_C(3000), &reservation));
    assert(reservation.base == 0u && reservation.length == 0u);
    assert(!nusantara_arm64_framebuffer_reservation_make(
        UINT64_MAX - UINT64_C(0x7ff), UINT64_C(0x1000),
        UINT64_C(4096), &reservation));
    assert(reservation.base == 0u && reservation.length == 0u);
    assert(!nusantara_arm64_framebuffer_reservation_make(
        UINT64_MAX - UINT64_C(0x1000), UINT64_C(0x1000),
        UINT64_C(4096), &reservation));
    assert(reservation.base == 0u && reservation.length == 0u);
    assert(!nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x1000), UINT64_C(0x1000), UINT64_C(4096), 0));

    /* Phase 99: build the exact array passed as extra_reservations to PMM. */
    assert(nusantara_arm64_framebuffer_reservation_append(
        UINT64_C(0xA00123), UINT64_C(0x1f00), UINT64_C(4096),
        extras, 2u, &count));
    assert(count == 1u);
    assert(extras[0].base == UINT64_C(0xA00000));
    assert(extras[0].length == UINT64_C(0x3000));
    assert(nusantara_arm64_framebuffer_reservation_append(
        UINT64_C(0xB00000), UINT64_C(0x1000), UINT64_C(4096),
        extras, 2u, &count));
    assert(count == 2u && extras[1].base == UINT64_C(0xB00000));
    assert(!nusantara_arm64_framebuffer_reservation_append(
        UINT64_C(0xC00000), UINT64_C(0x1000), UINT64_C(4096),
        extras, 2u, &count));
    assert(count == 2u);
    assert(!nusantara_arm64_framebuffer_reservation_append(
        UINT64_C(0xC00000), 0u, UINT64_C(4096),
        extras, 2u, &count));
    assert(count == 2u);
    assert(!nusantara_arm64_framebuffer_reservation_append(
        UINT64_C(0xC00000), UINT64_C(0x1000), UINT64_C(4096),
        extras, 2u, 0));
    return 0;
}
