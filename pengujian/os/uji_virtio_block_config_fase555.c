#include "../../src/runtime/os/arch/x86_64/virtio-block-config.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct fake_mmio {
    uint8_t generation;
    uint64_t capacity;
    unsigned int common_reads;
    unsigned int device_reads;
    int change_generation_after_capacity;
    int fail_common;
    int fail_device;
    uint8_t wrong_common_width;
    uint8_t wrong_device_width;
} fake_mmio;

static int read_common(void *context, uint32_t offset, uint8_t width,
                       uint64_t *value) {
    fake_mmio *fake = (fake_mmio *)context;
    if (fake->fail_common || offset != 21u || width != 1u) return -1;
    ++fake->common_reads;
    *value = fake->generation;
    return 0;
}

static int read_device(void *context, uint32_t offset, uint8_t width,
                       uint64_t *value) {
    fake_mmio *fake = (fake_mmio *)context;
    if (fake->fail_device || offset != 0u || width != 8u) return -1;
    ++fake->device_reads;
    *value = fake->capacity;
    if (fake->change_generation_after_capacity) ++fake->generation;
    return 0;
}

int main(void) {
    fake_mmio fake = { 7u, 4096u, 0u, 0u, 0, 0, 0, 0u, 0u };
    nus_virtio_blk_config_io io = {
        56u, 8u, read_common, read_device, &fake
    };
    nus_virtio_blk_capacity capacity = { 99u, 99u };
    uint8_t generation = 0u;
    uint64_t sectors = 0u;

    assert(nus_virtio_blk_config_read_generation(&io, &generation) == 0);
    assert(generation == 7u);
    assert(nus_virtio_blk_config_read_capacity(&io, &sectors) == 0);
    assert(sectors == 4096u);

    assert(nus_virtio_blk_config_get_capacity(&io, &capacity) == 0);
    assert(capacity.sectors == 4096u);
    assert(capacity.bytes == 2097152u);

    fake.generation = 1u;
    fake.device_reads = 0u;
    fake.change_generation_after_capacity = 1;
    assert(nus_virtio_blk_config_get_capacity(&io, &capacity) == -7);
    assert(capacity.sectors == 0u && capacity.bytes == 0u);

    fake.change_generation_after_capacity = 0;
    fake.common_reads = 0u;
    fake.device_reads = 0u;
    io.common_length = 21u;
    assert(nus_virtio_blk_config_get_capacity(&io, &capacity) == -3);
    io.common_length = 56u;
    io.device_length = 7u;
    assert(nus_virtio_blk_config_get_capacity(&io, &capacity) == -3);

    io.device_length = 8u;
    fake.fail_common = 1;
    assert(nus_virtio_blk_config_get_capacity(&io, &capacity) == -3);
    fake.fail_common = 0;
    fake.fail_device = 1;
    assert(nus_virtio_blk_config_get_capacity(&io, &capacity) == -4);

    fake.fail_device = 0;
    assert(nus_virtio_blk_config_read_generation(0, &generation) == -1);
    assert(nus_virtio_blk_config_read_capacity(0, &sectors) == -1);

    puts("Phase 555 VirtIO Block config reader: PASS");
    return 0;
}
