/* SPDX-License-Identifier: Apache-2.0 */
#include "framebuffer-reservation.h"

static int power_of_two(uint64_t value)
{
    return value != 0u && (value & (value - 1u)) == 0u;
}

int nusantara_arm64_framebuffer_reservation_make(
    uint64_t physical_base, uint64_t byte_length, uint64_t page_size,
    nusantara_os_memory_extent_t *reservation)
{
    uint64_t end, aligned_base, aligned_end, remainder;
    if (reservation == 0) return 0;
    reservation->base = 0u;
    reservation->length = 0u;
    if (byte_length == 0u || !power_of_two(page_size) ||
        physical_base > UINT64_MAX - byte_length)
        return 0;
    end = physical_base + byte_length;
    aligned_base = physical_base & ~(page_size - 1u);
    remainder = end & (page_size - 1u);
    if (remainder != 0u) {
        uint64_t padding = page_size - remainder;
        if (end > UINT64_MAX - padding) return 0;
        aligned_end = end + padding;
    } else {
        aligned_end = end;
    }
    if (aligned_end <= aligned_base) return 0;
    reservation->base = aligned_base;
    reservation->length = aligned_end - aligned_base;
    return 1;
}

int nusantara_arm64_framebuffer_reservation_append(
    uint64_t physical_base, uint64_t byte_length, uint64_t page_size,
    nusantara_os_memory_extent_t *extra_reservations,
    size_t capacity, size_t *count)
{
    nusantara_os_memory_extent_t candidate;
    if (count == 0 || extra_reservations == 0 || *count > capacity ||
        *count == capacity)
        return 0;
    if (!nusantara_arm64_framebuffer_reservation_make(
            physical_base, byte_length, page_size, &candidate))
        return 0;
    extra_reservations[*count] = candidate;
    ++*count;
    return 1;
}
