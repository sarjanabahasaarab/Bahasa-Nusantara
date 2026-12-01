/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include "framebuffer-reservation.h"

int main(void)
{
    nusantara_os_memory_extent_t reservation = { 1u, 2u };
    assert(nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x800123), UINT64_C(0x1f00), UINT64_C(4096),
        &reservation));
    assert(reservation.base == UINT64_C(0x800000));
    assert(reservation.length == UINT64_C(0x3000));

    assert(nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x900000), UINT64_C(0x2000), UINT64_C(4096),
        &reservation));
    assert(reservation.base == UINT64_C(0x900000));
    assert(reservation.length == UINT64_C(0x2000));

    assert(!nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x900000), 0u, UINT64_C(4096), &reservation));
    assert(reservation.base == 0u && reservation.length == 0u);
    assert(!nusantara_arm64_framebuffer_reservation_make(
        UINT64_C(0x900000), UINT64_C(0x1000), UINT64_C(3000),
        &reservation));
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
    return 0;
}
