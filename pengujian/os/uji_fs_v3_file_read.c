#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-v3-file-read.h"
#define BS 512u
#define NB 64u
typedef struct { uint8_t bytes[BS*NB]; int fail_lba; } disk_t;
static int disk_read(void *context,uint64_t lba,uint64_t count,void *out) {
    disk_t *disk=(disk_t *)context;
    if ((int)lba==disk->fail_lba || lba>NB || count>NB-lba) return -1;
    memcpy(out,disk->bytes+(size_t)lba*BS,(size_t)count*BS);
    return 0;
}
int main(void) {
    disk_t disk={{0},-1};
    nus_block_device device={&disk,NB,BS,disk_read,0};
    nus_fs_v3_format_layout layout;
    nus_fs_v3_mount mount={0};
    uint8_t bitmap[NB/8u];
    nus_fs_inode_v2_slot slots[4]={0};
    nus_fs_inode_v2_table table={slots,4u,3u};
    nus_fs_inode_v2 root={{1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 file={{2u,8u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},0u,0u};
    nus_fs_inode_v2 empty={{3u,0u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},0u,0u};
    nus_fs_block_bitmap allocator;
    uint64_t map_lba=0u,data_lba=0u;
    nus_fs_data_extent extent={0u,0u,1u};
    uint8_t map_bytes[BS]={0},map_scratch[BS],data_scratch[BS],output[16];
    size_t encoded_bytes=0u,bytes_read=99u;
    nus_fs_data_extent extents[4];

    assert(nus_fs_v3_format_plan_create(NB,BS,1u,12u,1u,&layout)==NUS_FS_V3_PLAN_OK);
    assert(nus_fs_block_bitmap_init(&allocator,bitmap,sizeof bitmap,NB,
        layout.data_start)==NUS_FS_BITMAP_OK);
    assert(nus_fs_block_allocate(&allocator,&map_lba)==NUS_FS_BITMAP_OK);
    assert(nus_fs_block_allocate(&allocator,&data_lba)==NUS_FS_BITMAP_OK);
    assert(map_lba==layout.data_start&&data_lba==layout.data_start+1u);
    file.extent_map_lba=map_lba;file.extent_map_blocks=1u;
    extent.physical_lba=data_lba;
    assert(nus_fs_extent_map_encode(&extent,1u,map_bytes,sizeof map_bytes,
        &encoded_bytes)==NUS_FS_EXTENT_MAP_OK);
    memcpy(disk.bytes+(size_t)map_lba*BS,map_bytes,BS);
    memcpy(disk.bytes+(size_t)data_lba*BS,"NUSANTAR",8u);

    slots[0].inode=root;slots[0].occupied=1;
    slots[1].inode=file;slots[1].occupied=1;
    slots[2].inode=empty;slots[2].occupied=1;
    mount.mounted=1;mount.layout=layout;mount.allocator=allocator;

    memset(output,0,sizeof output);
    assert(nus_fs_v3_file_read(&device,&mount,&table,2u,output,8u,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_OK);
    assert(bytes_read==8u&&memcmp(output,"NUSANTAR",8u)==0);

    bytes_read=77u;
    assert(nus_fs_v3_file_read(&device,&mount,&table,2u,output,7u,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_BUFFER_SMALL);
    assert(bytes_read==77u);
    assert(nus_fs_v3_file_read(&device,&mount,&table,1u,output,sizeof output,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_NOT_REGULAR);
    assert(nus_fs_v3_file_read(&device,&mount,&table,99u,output,sizeof output,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_NOT_FOUND);

    bytes_read=55u;
    assert(nus_fs_v3_file_read(&device,&mount,&table,3u,output,sizeof output,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_OK);
    assert(bytes_read==0u);

    assert(nus_fs_block_release(&mount.allocator,data_lba)==NUS_FS_BITMAP_OK);
    assert(nus_fs_v3_file_read(&device,&mount,&table,2u,output,sizeof output,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_RANGE);
    assert(nus_fs_block_allocate(&mount.allocator,&data_lba)==NUS_FS_BITMAP_OK);

    disk.fail_lba=(int)data_lba;bytes_read=44u;
    assert(nus_fs_v3_file_read(&device,&mount,&table,2u,output,sizeof output,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_DEVICE);
    assert(bytes_read==44u);
    disk.fail_lba=-1;

    extent.physical_lba=layout.bitmap_start;
    assert(nus_fs_extent_map_encode(&extent,1u,map_bytes,sizeof map_bytes,
        &encoded_bytes)==NUS_FS_EXTENT_MAP_OK);
    memcpy(disk.bytes+(size_t)map_lba*BS,map_bytes,BS);
    assert(nus_fs_v3_file_read(&device,&mount,&table,2u,output,sizeof output,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_RANGE);

    extent.physical_lba=map_lba;
    assert(nus_fs_extent_map_encode(&extent,1u,map_bytes,sizeof map_bytes,
        &encoded_bytes)==NUS_FS_EXTENT_MAP_OK);
    memcpy(disk.bytes+(size_t)map_lba*BS,map_bytes,BS);
    assert(nus_fs_v3_file_read(&device,&mount,&table,2u,output,sizeof output,
        map_scratch,sizeof map_scratch,extents,4u,data_scratch,
        sizeof data_scratch,&bytes_read)==NUS_FS_V3_FILE_READ_EXTENT_MAP);
    return 0;
}
