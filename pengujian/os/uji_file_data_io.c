#include "../../src/runtime/os/components/09-file-data-io.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>

#define BLOCK_SIZE 512u
#define DISK_BLOCKS 8u

typedef struct { uint8_t bytes[DISK_BLOCKS][BLOCK_SIZE]; int fail_lba; } mock_disk;

static int mock_read(void *context, uint64_t lba, uint64_t count, void *buffer) {
    mock_disk *disk = (mock_disk *)context;
    if (disk == 0 || buffer == 0 || count != 1u ||
        lba >= DISK_BLOCKS || (int)lba == disk->fail_lba) return -1;
    memcpy(buffer, disk->bytes[lba], BLOCK_SIZE);
    return 0;
}
static int mock_write(void *context, uint64_t lba, uint64_t count,
                      const void *buffer) {
    mock_disk *disk = (mock_disk *)context;
    if (disk == 0 || buffer == 0 || count != 1u ||
        lba >= DISK_BLOCKS || (int)lba == disk->fail_lba) return -1;
    memcpy(disk->bytes[lba], buffer, BLOCK_SIZE);
    return 0;
}

int main(void) {
    mock_disk disk = {{{0}}, -1};
    nus_block_device device = {&disk, DISK_BLOCKS, BLOCK_SIZE,
                               mock_read, mock_write};
    nus_fs_data_extent extents[2] = {{0u, 3u, 1u}, {1u, 5u, 1u}};
    uint8_t output[600], scratch[BLOCK_SIZE];
    for (size_t i = 0u; i < BLOCK_SIZE; ++i) {
        disk.bytes[3][i] = (uint8_t)(i & 0xffu);
        disk.bytes[5][i] = (uint8_t)((i + 7u) & 0xffu);
    }
    assert(nus_fs_file_read_extents(&device, extents, 2u, 600u,
        output, sizeof output, scratch, sizeof scratch) == NUS_FS_DATA_OK);
    assert(output[0] == disk.bytes[3][0]);
    assert(output[511] == disk.bytes[3][511]);
    assert(output[512] == disk.bytes[5][0]);
    assert(output[599] == disk.bytes[5][87]);
    assert(nus_fs_file_read_extents(&device, extents, 2u, 601u,
        output, 600u, scratch, sizeof scratch) == NUS_FS_DATA_BUFFER_SMALL);
    {
        nus_fs_data_extent gap[2] = {{0u, 3u, 1u}, {2u, 5u, 1u}};
        assert(nus_fs_file_read_extents(&device, gap, 2u, 600u,
            output, sizeof output, scratch, sizeof scratch)
            == NUS_FS_DATA_EXTENT_CORRUPT);
    }
    {
        nus_fs_data_extent overlap[2] = {{0u, 3u, 1u}, {1u, 3u, 1u}};
        assert(nus_fs_file_read_extents(&device, overlap, 2u, 600u,
            output, sizeof output, scratch, sizeof scratch)
            == NUS_FS_DATA_EXTENT_CORRUPT);
    }
    {
        nus_fs_data_extent short_map = {0u, 3u, 1u};
        assert(nus_fs_file_read_extents(&device, &short_map, 1u, 600u,
            output, sizeof output, scratch, sizeof scratch)
            == NUS_FS_DATA_EXTENT_CORRUPT);
    }
    disk.fail_lba = 5;
    assert(nus_fs_file_read_extents(&device, extents, 2u, 600u,
        output, sizeof output, scratch, sizeof scratch) == NUS_FS_DATA_DEVICE);
    assert(nus_fs_file_read_extents(&device, extents, 2u, 0u,
        output, sizeof output, scratch, sizeof scratch) == NUS_FS_DATA_OK);

    /* Writing file extents only touches caller-reserved data blocks and
       zero-pads the final physical block before it is published. */
    {
        uint8_t input[600];
        uint64_t written = 99u;
        nus_fs_data_extent write_map[2] = {{0u,3u,1u},{1u,5u,1u}};
        for (size_t i=0u;i<sizeof input;++i) input[i]=(uint8_t)(i*3u+1u);
        disk.fail_lba=-1;
        memset(disk.bytes[3],0xA5,BLOCK_SIZE);
        memset(disk.bytes[5],0xA5,BLOCK_SIZE);
        assert(nus_fs_file_write_extents(&device,3u,write_map,2u,input,
            sizeof input,scratch,sizeof scratch,&written)==NUS_FS_DATA_OK);
        assert(written==2u);
        assert(memcmp(disk.bytes[3],input,BLOCK_SIZE)==0);
        assert(memcmp(disk.bytes[5],input+BLOCK_SIZE,88u)==0);
        for(size_t i=88u;i<BLOCK_SIZE;++i) assert(disk.bytes[5][i]==0u);

        /* Reject metadata LBAs and malformed/overlapping maps before writing. */
        {
            nus_fs_data_extent bad={0u,2u,2u};
            written=77u;
            assert(nus_fs_file_write_extents(&device,3u,&bad,1u,input,
                sizeof input,scratch,sizeof scratch,&written)==NUS_FS_DATA_RANGE);
            assert(written==0u);
        }
        {
            nus_fs_data_extent overlap[2]={{0u,3u,1u},{1u,3u,1u}};
            written=77u;
            assert(nus_fs_file_write_extents(&device,3u,overlap,2u,input,
                sizeof input,scratch,sizeof scratch,&written)==NUS_FS_DATA_EXTENT_CORRUPT);
            assert(written==0u);
        }

        /* A mid-stream device error reports only completed blocks. The caller
           must leave the extents unpublished and reclaim them on recovery. */
        disk.fail_lba=5;
        written=77u;
        assert(nus_fs_file_write_extents(&device,3u,write_map,2u,input,
            sizeof input,scratch,sizeof scratch,&written)==NUS_FS_DATA_DEVICE);
        assert(written==1u);
        disk.fail_lba=-1;

        written=77u;
        assert(nus_fs_file_write_extents(&device,3u,0,0u,0,0u,
            scratch,sizeof scratch,&written)==NUS_FS_DATA_OK);
        assert(written==0u);
    }
    return 0;
}
