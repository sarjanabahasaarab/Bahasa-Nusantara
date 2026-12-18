#include "../../src/runtime/os/arch/x86_64/virtio-block-capacity.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_config {
    uint8_t generation;
    uint64_t sectors;
    unsigned int generation_reads;
    unsigned int capacity_reads;
    unsigned int change_on_capacity;
    int fail_generation;
    int fail_capacity;
    int change_always;
} fake_config;

static int read_generation(void *context, uint8_t *value) {
    fake_config *f = (fake_config *)context;
    if (f->fail_generation) return -1;
    ++f->generation_reads;
    *value = f->generation;
    return 0;
}

static int read_capacity(void *context, uint64_t *value) {
    fake_config *f = (fake_config *)context;
    if (f->fail_capacity) return -1;
    ++f->capacity_reads;
    *value = f->sectors;
    if (f->change_always ||
        (f->change_on_capacity != 0u &&
         f->capacity_reads == f->change_on_capacity))
        ++f->generation;
    return 0;
}

int main(void) {
    fake_config f = { 4u, 1024u, 0u, 0u, 0u, 0, 0, 0 };
    nus_virtio_blk_capacity capacity = { 99u, 99u };

    assert(nus_virtio_blk_get_capacity(read_generation, read_capacity,
        &f, &capacity) == 0);
    assert(capacity.sectors == 1024u && capacity.bytes == 524288u);

    f.generation = 1u; f.sectors = 2048u;
    f.generation_reads = 0u; f.capacity_reads = 0u; f.change_on_capacity = 1u;
    assert(nus_virtio_blk_get_capacity(read_generation, read_capacity,
        &f, &capacity) == 0);
    assert(capacity.sectors == 2048u && f.capacity_reads == 2u);

    f.change_on_capacity = 0u; f.change_always = 1;
    f.capacity_reads = 0u; f.generation_reads = 0u; f.sectors = 1u;
    assert(nus_virtio_blk_get_capacity(read_generation, read_capacity,
        &f, &capacity) == -7);
    assert(capacity.sectors == 0u && capacity.bytes == 0u);

    f.change_always = 0; f.sectors = 0u;
    assert(nus_virtio_blk_get_capacity(read_generation, read_capacity,
        &f, &capacity) == -6);
    f.sectors = UINT64_MAX;
    assert(nus_virtio_blk_get_capacity(read_generation, read_capacity,
        &f, &capacity) == -6);

    f.fail_capacity = 1;
    assert(nus_virtio_blk_get_capacity(read_generation, read_capacity,
        &f, &capacity) == -4);
    f.fail_capacity = 0; f.fail_generation = 1;
    assert(nus_virtio_blk_get_capacity(read_generation, read_capacity,
        &f, &capacity) == -3);

    puts("Phase 554 VirtIO Block capacity discovery: PASS");
    return 0;
}
