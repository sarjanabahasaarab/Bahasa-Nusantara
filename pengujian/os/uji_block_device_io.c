#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-block-device-io.h"

typedef struct {
    uint8_t bytes[8u * 16u];
    unsigned reads;
    unsigned writes;
    int fail;
} mock_disk;

static int mock_read(void *context, uint64_t lba, uint64_t count, void *buffer) {
    mock_disk *disk = (mock_disk *)context;
    size_t offset = (size_t)lba * 16u;
    size_t length = (size_t)count * 16u;
    ++disk->reads;
    if (disk->fail) return -1;
    memcpy(buffer, disk->bytes + offset, length);
    return 0;
}

static int mock_write(void *context, uint64_t lba, uint64_t count,
                      const void *buffer) {
    mock_disk *disk = (mock_disk *)context;
    size_t offset = (size_t)lba * 16u;
    size_t length = (size_t)count * 16u;
    ++disk->writes;
    if (disk->fail) return -1;
    memcpy(disk->bytes + offset, buffer, length);
    return 0;
}

int main(void) {
    mock_disk disk = {{0},0u,0u,0};
    uint8_t input[32], output[32];
    nus_block_device device = {&disk,8u,16u,mock_read,mock_write};
    nus_block_device no_read = {&disk,8u,16u,0,mock_write};
    nus_block_device no_write = {&disk,8u,16u,mock_read,0};
    memset(input,0xA5,sizeof input);
    memset(output,0,sizeof output);

    assert(nus_block_device_write(&device,2u,2u,input,sizeof input) == NUS_BLOCK_IO_OK);
    assert(disk.writes == 1u);
    assert(nus_block_device_read(&device,2u,2u,output,sizeof output) == NUS_BLOCK_IO_OK);
    assert(disk.reads == 1u && memcmp(input,output,sizeof input) == 0);

    assert(nus_block_device_read(&device,8u,1u,output,sizeof output) == NUS_BLOCK_IO_RANGE);
    assert(nus_block_device_read(&device,7u,2u,output,sizeof output) == NUS_BLOCK_IO_RANGE);
    assert(nus_block_device_write(&device,0u,0u,input,sizeof input) == NUS_BLOCK_IO_INVALID);
    assert(nus_block_device_read(&device,0u,2u,output,31u) == NUS_BLOCK_IO_BUFFER_SMALL);
    assert(nus_block_device_read(&device,0u,1u,0,sizeof output) == NUS_BLOCK_IO_INVALID);
    assert(nus_block_device_read(&no_read,0u,1u,output,sizeof output) == NUS_BLOCK_IO_INVALID);
    assert(nus_block_device_write(&no_write,0u,1u,input,sizeof input) == NUS_BLOCK_IO_INVALID);

    disk.fail = 1;
    assert(nus_block_device_read(&device,0u,1u,output,sizeof output) == NUS_BLOCK_IO_FAILED);
    assert(nus_block_device_write(&device,0u,1u,input,sizeof input) == NUS_BLOCK_IO_FAILED);

    device.total_blocks = UINT64_MAX;
    assert(nus_block_device_read(&device,0u,UINT64_MAX,output,SIZE_MAX) ==
           NUS_BLOCK_IO_BUFFER_SMALL);
    return 0;
}
