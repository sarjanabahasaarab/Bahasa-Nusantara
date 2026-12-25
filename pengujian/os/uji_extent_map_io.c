#include "../../src/runtime/os/components/09-extent-map-io.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

#define BLOCK_SIZE 512u
#define DISK_BLOCKS 16u

typedef struct { uint8_t bytes[DISK_BLOCKS][BLOCK_SIZE]; int fail_read; int fail_write; } mock_disk;

static int mock_read(void *context, uint64_t lba, uint64_t count, void *buffer) {
    mock_disk *disk = (mock_disk *)context;
    if (disk->fail_read || lba > DISK_BLOCKS || count > DISK_BLOCKS - lba) return -1;
    memcpy(buffer, &disk->bytes[lba][0], (size_t)count * BLOCK_SIZE);
    return 0;
}
static int mock_write(void *context, uint64_t lba, uint64_t count, const void *buffer) {
    mock_disk *disk = (mock_disk *)context;
    if (disk->fail_write || lba > DISK_BLOCKS || count > DISK_BLOCKS - lba) return -1;
    memcpy(&disk->bytes[lba][0], buffer, (size_t)count * BLOCK_SIZE);
    return 0;
}

int main(void) {
    mock_disk disk = {{{0}}, 0, 0};
    nus_block_device device = {&disk, DISK_BLOCKS, BLOCK_SIZE, mock_read, mock_write};
    nus_fs_data_extent source[2] = {{0u, 30u, 2u}, {2u, 50u, 1u}};
    nus_fs_data_extent loaded[2] = {{0}};
    uint8_t buffer[BLOCK_SIZE] = {0};
    size_t count = 0u;
    uint64_t blocks = 0u;

    assert(nus_fs_extent_map_store(&device, 2u, source, 2u, buffer,
        sizeof buffer, &blocks) == NUS_FS_EXTENT_IO_OK);
    assert(blocks == 1u);
    assert(disk.bytes[2][72] == 0u);
    memset(buffer, 0, sizeof buffer);
    assert(nus_fs_extent_map_load(&device, 2u, buffer, sizeof buffer,
        loaded, 2u, &count, &blocks) == NUS_FS_EXTENT_IO_OK);
    assert(count == 2u && blocks == 1u);
    assert(loaded[1].logical_block == 2u && loaded[1].physical_lba == 50u);

    assert(nus_fs_extent_map_load(&device, 2u, buffer, sizeof buffer,
        loaded, 1u, &count, &blocks) == NUS_FS_EXTENT_IO_BUFFER_SMALL);
    assert(nus_fs_extent_map_store(&device, 2u, source, 2u, buffer,
        40u, &blocks) == NUS_FS_EXTENT_IO_BUFFER_SMALL);
    assert(nus_fs_extent_map_load(&device, DISK_BLOCKS, buffer, sizeof buffer,
        loaded, 2u, &count, &blocks) == NUS_FS_EXTENT_IO_RANGE);

    disk.fail_read = 1;
    assert(nus_fs_extent_map_load(&device, 2u, buffer, sizeof buffer,
        loaded, 2u, &count, &blocks) == NUS_FS_EXTENT_IO_DEVICE);
    disk.fail_read = 0;
    disk.fail_write = 1;
    assert(nus_fs_extent_map_store(&device, 2u, source, 2u, buffer,
        sizeof buffer, &blocks) == NUS_FS_EXTENT_IO_DEVICE);
    return 0;
}
