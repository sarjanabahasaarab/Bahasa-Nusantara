#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/08-block-range.h"

#define TEST_BLOCKS 8u
#define TEST_BLOCK_SIZE 512u

typedef struct {
    uint8_t bytes[TEST_BLOCKS * TEST_BLOCK_SIZE];
    unsigned reads;
    unsigned writes;
    unsigned flushes;
    int fail_read;
    int fail_write;
    int fail_flush;
} fake_disk;

static int fake_read(void *context, uint64_t lba, uint32_t blocks,
                     void *buffer, size_t bytes) {
    fake_disk *disk = (fake_disk *)context;
    if (disk == NULL || buffer == NULL ||
        bytes != (size_t)blocks * TEST_BLOCK_SIZE ||
        lba > TEST_BLOCKS || blocks > TEST_BLOCKS - lba ||
        disk->fail_read) return -1;
    memcpy(buffer, disk->bytes + (size_t)lba * TEST_BLOCK_SIZE, bytes);
    ++disk->reads;
    return 0;
}

static int fake_write(void *context, uint64_t lba, uint32_t blocks,
                      const void *buffer, size_t bytes) {
    fake_disk *disk = (fake_disk *)context;
    if (disk == NULL || buffer == NULL ||
        bytes != (size_t)blocks * TEST_BLOCK_SIZE ||
        lba > TEST_BLOCKS || blocks > TEST_BLOCKS - lba ||
        disk->fail_write) return -1;
    memcpy(disk->bytes + (size_t)lba * TEST_BLOCK_SIZE, buffer, bytes);
    ++disk->writes;
    return 0;
}

static int fake_flush(void *context) {
    fake_disk *disk = (fake_disk *)context;
    if (disk == NULL || disk->fail_flush) return -1;
    ++disk->flushes;
    return 0;
}

int main(void) {
    fake_disk disk = {0};
    uint8_t write_buffer[2u * TEST_BLOCK_SIZE];
    uint8_t read_buffer[2u * TEST_BLOCK_SIZE];
    nus_block_range_device device = {
        TEST_BLOCKS, TEST_BLOCK_SIZE, 0u, &disk,
        fake_read, fake_write, fake_flush
    };
    const nus_block_request request = {2u, 2u};

    for (size_t i = 0u; i < sizeof write_buffer; ++i)
        write_buffer[i] = (uint8_t)(i ^ 0x5Au);
    memset(read_buffer, 0, sizeof read_buffer);

    assert(nus_block_range_device_validate(&device) == NUS_BLOCK_OK);
    assert(nus_block_range_device_write(&device, request, write_buffer,
                                  sizeof write_buffer) == NUS_BLOCK_OK);
    assert(disk.writes == 1u);
    assert(nus_block_range_device_read(&device, request, read_buffer,
                                 sizeof read_buffer) == NUS_BLOCK_OK);
    assert(disk.reads == 1u);
    assert(memcmp(write_buffer, read_buffer, sizeof write_buffer) == 0);

    /* A request may end exactly at capacity, but may not cross it. */
    assert(nus_block_range_device_read(&device, (nus_block_request){6u, 2u},
                                 read_buffer, sizeof read_buffer) == NUS_BLOCK_OK);
    assert(nus_block_range_device_read(&device, (nus_block_request){7u, 2u},
                                 read_buffer, sizeof read_buffer) == NUS_BLOCK_OUT_OF_RANGE);
    assert(nus_block_range_device_read(&device, (nus_block_request){8u, 1u},
                                 read_buffer, TEST_BLOCK_SIZE) == NUS_BLOCK_OUT_OF_RANGE);
    assert(nus_block_range_device_read(&device, (nus_block_request){0u, 0u},
                                 read_buffer, sizeof read_buffer) == NUS_BLOCK_INVALID);
    assert(nus_block_range_device_read(&device, request, read_buffer,
                                 sizeof read_buffer - 1u) == NUS_BLOCK_BUFFER_TOO_SMALL);
    assert(nus_block_range_device_read(&device, request, NULL,
                                 sizeof read_buffer) == NUS_BLOCK_INVALID);

    /* Read-only devices reject writes before reaching the backend. */
    device.read_only = 1u;
    assert(nus_block_range_device_validate(&device) == NUS_BLOCK_OK);
    assert(nus_block_range_device_write(&device, request, write_buffer,
                                  sizeof write_buffer) == NUS_BLOCK_READ_ONLY);
    assert(disk.writes == 1u);
    device.read_only = 0u;

    /* Backend failures are surfaced; they are never reported as success. */
    disk.fail_read = 1;
    assert(nus_block_range_device_read(&device, request, read_buffer,
                                 sizeof read_buffer) == NUS_BLOCK_IO_ERROR);
    disk.fail_read = 0;
    disk.fail_write = 1;
    assert(nus_block_range_device_write(&device, request, write_buffer,
                                  sizeof write_buffer) == NUS_BLOCK_IO_ERROR);
    disk.fail_write = 0;
    assert(nus_block_range_device_flush(&device) == NUS_BLOCK_OK);
    assert(disk.flushes == 1u);
    disk.fail_flush = 1;
    assert(nus_block_range_device_flush(&device) == NUS_BLOCK_IO_ERROR);
    device.flush = NULL;
    assert(nus_block_range_device_flush(&device) == NUS_BLOCK_UNSUPPORTED);

    /* Invalid device descriptors are rejected at the boundary. */
    assert(nus_block_range_device_validate(NULL) == NUS_BLOCK_INVALID);
    device.capacity_blocks = 0u;
    assert(nus_block_range_device_read(&device, request, read_buffer,
                                 sizeof read_buffer) == NUS_BLOCK_INVALID);
    device.capacity_blocks = TEST_BLOCKS;
    device.read = NULL;
    assert(nus_block_range_device_validate(&device) == NUS_BLOCK_INVALID);
    device.read = fake_read;
    device.write = NULL;
    assert(nus_block_range_device_validate(&device) == NUS_BLOCK_INVALID);
    device.read_only = 2u;
    assert(nus_block_range_device_validate(&device) == NUS_BLOCK_INVALID);

    return 0;
}
