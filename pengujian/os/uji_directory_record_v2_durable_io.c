#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-directory-record-v2-durable-io.h"
#include "09-directory-record-v2-io.h"

#define BS 512u
#define NB 128u
typedef struct {
    uint8_t bytes[NB * BS];
    uint64_t fail_write_lba;
    int fail_write;
    unsigned flushes;
} mock_disk;

static int mock_read(void *context,uint64_t lba,uint64_t blocks,void *buffer) {
    mock_disk *disk=(mock_disk *)context;
    if(lba>NB||blocks>NB-lba)return -1;
    memcpy(buffer,disk->bytes+(size_t)lba*BS,(size_t)blocks*BS);
    return 0;
}
static int mock_write(void *context,uint64_t lba,uint64_t blocks,const void *buffer) {
    mock_disk *disk=(mock_disk *)context;
    if(disk->fail_write&&lba==disk->fail_write_lba)return -1;
    if(lba>NB||blocks>NB-lba)return -1;
    memcpy(disk->bytes+(size_t)lba*BS,buffer,(size_t)blocks*BS);
    return 0;
}
static int mock_flush(void *context) {
    mock_disk *disk=(mock_disk *)context;
    ++disk->flushes;
    return 0;
}

int main(void) {
    mock_disk disk={{0},0u,0,0u};
    nus_block_device device={&disk,NB,BS,mock_read,mock_write};
    nus_fs_journal_durable_device durable={&device,&disk,mock_flush};
    nus_fs_v3_format_layout layout;
    nus_fs_inode_v2_slot slots[8]={0};
    nus_fs_inode_v2_table inodes={slots,8u,2u};
    nus_fs_inode_v2 root={{1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 child={{2u,12u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},0u,0u};
    nus_fs_directory_entry entries[16],loaded_entries[16];
    nus_fs_directory_table directories,loaded;
    uint8_t payload[12u*BS],header[BS];
    uint64_t replayed=99u;
    nus_fs_journal_range allowed;

    assert(nus_fs_v3_format_plan_create(NB,BS,2u,12u,1u,&layout)==
        NUS_FS_V3_PLAN_OK);
    assert(layout.directory_blocks==11u);
    slots[0].inode=root;slots[0].occupied=1;
    slots[1].inode=child;slots[1].occupied=1;
    assert(nus_fs_directory_table_init(&directories,entries,16u)==NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories,1u,2u,"hello.txt",9u)==
        NUS_FS_DIR_OK);

    assert(nus_fs_directory_records_v2_commit_durable(&durable,&layout,
        &inodes,&directories,payload,sizeof payload,header,sizeof header,1u)==
        NUS_FS_DIR_V2_DURABLE_OK);
    assert(disk.flushes>=4u);
    assert(disk.bytes[(size_t)layout.directory_start*BS]==1u);
    assert(memcmp(disk.bytes+(size_t)layout.journal_start*BS,"NUSJNB02",8u)!=0);

    assert(nus_fs_directory_table_init(&loaded,loaded_entries,16u)==NUS_FS_DIR_OK);
    {
        uint64_t blocks_read=0u;
        assert(nus_fs_directory_records_v2_load(&device,layout.directory_start,
            layout.directory_blocks,&inodes,&loaded,entries,16u,payload,
            sizeof payload,&blocks_read)==NUS_FS_DIR_IO_OK);
        assert(blocks_read==layout.directory_blocks);
        assert(nus_fs_directory_find(&loaded,1u,"hello.txt",9u)!=0);
    }

    /* A failed home write leaves a committed redo record for scoped recovery. */
    assert(nus_fs_directory_insert(&directories,1u,2u,"second.txt",10u)==
        NUS_FS_DIR_OK);
    disk.fail_write=1;disk.fail_write_lba=layout.directory_start;
    assert(nus_fs_directory_records_v2_commit_durable(&durable,&layout,
        &inodes,&directories,payload,sizeof payload,header,sizeof header,2u)==
        NUS_FS_DIR_V2_DURABLE_JOURNAL);
    assert(memcmp(disk.bytes+(size_t)layout.journal_start*BS,"NUSJNB02",8u)==0);
    disk.fail_write=0;
    allowed.start_lba=layout.directory_start;
    allowed.block_count=layout.directory_blocks;
    assert(nus_fs_journal_batch_recover_durable_scoped(&durable,
        layout.journal_start,layout.journal_blocks,&allowed,1u,payload,
        sizeof payload,header,sizeof header,&replayed)==NUS_FS_JOURNAL_OK);
    assert(replayed==2u);
    assert(memcmp(disk.bytes+(size_t)layout.journal_start*BS,"NUSJNB02",8u)!=0);
    assert(nus_fs_directory_records_v2_load(&device,layout.directory_start,
        layout.directory_blocks,&inodes,&loaded,entries,16u,payload,
        sizeof payload,&replayed)==NUS_FS_DIR_IO_OK);
    assert(nus_fs_directory_find(&loaded,1u,"second.txt",10u)!=0);

    /* Invalid parent and invalid names are rejected before disk writes. */
    assert(nus_fs_directory_table_init(&directories,entries,16u)==NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories,2u,1u,"bad-parent",10u)==
        NUS_FS_DIR_OK);
    {
        unsigned before=disk.flushes;
        assert(nus_fs_directory_records_v2_commit_durable(&durable,&layout,
            &inodes,&directories,payload,sizeof payload,header,sizeof header,3u)==
            NUS_FS_DIR_V2_DURABLE_INODE);
        assert(disk.flushes==before);
    }
    assert(nus_fs_directory_table_init(&directories,entries,16u)==NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories,1u,2u,"bad/name",8u)==
        NUS_FS_DIR_INVALID);
    assert(nus_fs_directory_records_v2_commit_durable(&durable,&layout,
        &inodes,&directories,payload,sizeof payload,header,sizeof header,0u)==
        NUS_FS_DIR_V2_DURABLE_INVALID);

    assert(nus_fs_directory_table_init(&directories,entries,16u)==NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories,1u,1u,"self",4u)==
        NUS_FS_DIR_OK);
    assert(nus_fs_directory_records_v2_commit_durable(&durable,&layout,
        &inodes,&directories,payload,sizeof payload,header,sizeof header,3u)==
        NUS_FS_DIR_V2_DURABLE_NAME);

    {
        nus_fs_inode_v2_slot saved=slots[0];
        slots[0].occupied=0;
        --inodes.count;
        assert(nus_fs_directory_table_init(&directories,entries,16u)==NUS_FS_DIR_OK);
        assert(nus_fs_directory_records_v2_commit_durable(&durable,&layout,
            &inodes,&directories,payload,sizeof payload,header,sizeof header,3u)==
            NUS_FS_DIR_V2_DURABLE_INODE);
        slots[0]=saved;
        ++inodes.count;
    }
    return 0;
}
