#include "../../src/runtime/os/components/19-gpt-partition.h"
#include <assert.h>
#include <stdint.h>

int main(void) {
    const nus_gpt_partition_range first = {34u, 100u};
    const nus_gpt_partition_range adjacent = {101u, 200u};
    const nus_gpt_partition_range overlap = {100u, 120u};
    const nus_gpt_partition_range reversed = {20u, 10u};
    const nus_gpt_partition_range before_usable = {1u, 10u};
    const nus_gpt_partition_range backup_header = {90u, 99u};
    const nus_gpt_partition_range last_usable = {90u, 98u};

    assert(nus_gpt_partition_range_valid(first, 1024u) == 1);
    assert(nus_gpt_partition_range_valid(last_usable, 100u) == 1);
    assert(nus_gpt_partition_range_valid(reversed, 1024u) == 0);
    assert(nus_gpt_partition_range_valid(before_usable, 1024u) == 0);
    assert(nus_gpt_partition_range_valid(backup_header, 100u) == 0);
    assert(nus_gpt_partition_range_valid(first, 1u) == 0);
    assert(nus_gpt_partition_range_valid(first, 2u) == 0);
    assert(nus_gpt_partition_range_valid(first, 101u) == 0);

    assert(nus_gpt_partition_ranges_overlap(first, overlap) == 1);
    assert(nus_gpt_partition_ranges_overlap(first, adjacent) == 0);
    assert(nus_gpt_partition_ranges_overlap(first, first) == 1);
    assert(nus_gpt_partition_ranges_overlap(reversed, first) == 0);
    assert(nus_gpt_partition_ranges_overlap(first, reversed) == 0);

    return 0;
}
