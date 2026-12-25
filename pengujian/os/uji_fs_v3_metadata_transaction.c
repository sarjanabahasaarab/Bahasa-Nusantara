#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-v3-metadata-transaction.h"

#define BS 512u
#define NB 128u
#define JOURNAL_BLOCKS 20u
#define PAYLOAD_BLOCKS 14u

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
static void set_allocated(uint8_t *bitmap,uint64_t block) {
    bitmap[(size_t)(block/8u)]|=(uint8_t)(1u<<(block%8u));
}

int main(void) {
    mock_disk disk={{0},0u,0,0u};
    nus_block_device device={&disk,NB,BS,mock_read,mock_write};
    nus_fs_journal_durable_device durable={&device,&disk,mock_flush};
    nus_fs_v3_format_layout layout,small_journal_layout;
    uint8_t bitmap_image[BS]={0};
    uint8_t inode_image[2u*BS],directory_image[11u*BS];
    uint8_t payload[PAYLOAD_BLOCKS*BS],header[BS];
    nus_fs_journal_range allowed[3];
    uint64_t replayed=0u;
    unsigned before_flush;

    assert(nus_fs_v3_format_plan_create(NB,BS,2u,JOURNAL_BLOCKS,1u,&layout)==
        NUS_FS_V3_PLAN_OK);
    assert(layout.bitmap_blocks==1u&&layout.inode_table_blocks==2u&&
        layout.directory_blocks==11u);
    assert(nus_fs_v3_format_plan_create(NB,BS,2u,12u,1u,
        &small_journal_layout)==NUS_FS_V3_PLAN_OK);
    memset(inode_image,0x31,sizeof inode_image);
    memset(directory_image,0x42,sizeof directory_image);

    /* Metadata reservation bits are mandatory and validated before I/O. */
    assert(nus_fs_v3_metadata_commit_durable(&durable,&layout,
        bitmap_image,sizeof bitmap_image,inode_image,sizeof inode_image,
        directory_image,sizeof directory_image,payload,sizeof payload,
        header,sizeof header,1u)==NUS_FS_V3_METADATA_TX_BITMAP);
    assert(disk.flushes==0u);

    for(uint64_t block=0u;block<layout.data_start;++block)
        set_allocated(bitmap_image,block);
    before_flush=disk.flushes;
    assert(nus_fs_v3_metadata_commit_durable(&durable,&layout,
        bitmap_image,sizeof bitmap_image,inode_image,sizeof inode_image,
        directory_image,sizeof directory_image,payload,sizeof payload,
        header,sizeof header,1u)==NUS_FS_V3_METADATA_TX_OK);
    assert(disk.flushes==before_flush+4u);
    assert(memcmp(disk.bytes+(size_t)layout.bitmap_start*BS,
        bitmap_image,BS)==0);
    assert(memcmp(disk.bytes+(size_t)layout.inode_table_start*BS,
        inode_image,sizeof inode_image)==0);
    assert(memcmp(disk.bytes+(size_t)layout.directory_start*BS,
        directory_image,sizeof directory_image)==0);
    assert(memcmp(disk.bytes+(size_t)layout.journal_start*BS,"NUSJNB02",8u)!=0);

    /* Journal capacity is checked before any durable write. */
    before_flush=disk.flushes;
    assert(nus_fs_v3_metadata_commit_durable(&durable,&small_journal_layout,
        bitmap_image,sizeof bitmap_image,inode_image,sizeof inode_image,
        directory_image,sizeof directory_image,payload,sizeof payload,
        header,sizeof header,2u)==NUS_FS_V3_METADATA_TX_CAPACITY);
    assert(disk.flushes==before_flush);

    /* Buffer aliasing is rejected before the payload is overwritten. */
    memset(payload,0,sizeof payload);
    memcpy(payload,bitmap_image,BS);
    assert(nus_fs_v3_metadata_commit_durable(&durable,&layout,
        payload,sizeof payload,inode_image,sizeof inode_image,
        directory_image,sizeof directory_image,payload,sizeof payload,
        header,sizeof header,2u)==NUS_FS_V3_METADATA_TX_ALIAS);

    /* A mid-commit home write failure leaves a committed transaction.
       Scoped recovery must replay all three metadata regions. */
    memset(disk.bytes+(size_t)layout.bitmap_start*BS,0,BS);
    memset(disk.bytes+(size_t)layout.inode_table_start*BS,0,sizeof inode_image);
    memset(disk.bytes+(size_t)layout.directory_start*BS,0,sizeof directory_image);
    memset(inode_image,0x53,sizeof inode_image);
    memset(directory_image,0x64,sizeof directory_image);
    disk.fail_write=1;disk.fail_write_lba=layout.inode_table_start;
    assert(nus_fs_v3_metadata_commit_durable(&durable,&layout,
        bitmap_image,sizeof bitmap_image,inode_image,sizeof inode_image,
        directory_image,sizeof directory_image,payload,sizeof payload,
        header,sizeof header,3u)==NUS_FS_V3_METADATA_TX_JOURNAL);
    assert(memcmp(disk.bytes+(size_t)layout.journal_start*BS,"NUSJNB02",8u)==0);
    disk.fail_write=0;
    allowed[0]=(nus_fs_journal_range){layout.bitmap_start,layout.bitmap_blocks};
    allowed[1]=(nus_fs_journal_range){layout.inode_table_start,layout.inode_table_blocks};
    allowed[2]=(nus_fs_journal_range){layout.directory_start,layout.directory_blocks};
    assert(nus_fs_journal_batch_recover_durable_scoped(&durable,
        layout.journal_start,layout.journal_blocks,allowed,3u,payload,
        sizeof payload,header,sizeof header,&replayed)==NUS_FS_JOURNAL_OK);
    assert(replayed==3u);
    assert(memcmp(disk.bytes+(size_t)layout.bitmap_start*BS,
        bitmap_image,BS)==0);
    assert(memcmp(disk.bytes+(size_t)layout.inode_table_start*BS,
        inode_image,sizeof inode_image)==0);
    assert(memcmp(disk.bytes+(size_t)layout.directory_start*BS,
        directory_image,sizeof directory_image)==0);
    assert(memcmp(disk.bytes+(size_t)layout.journal_start*BS,"NUSJNB02",8u)!=0);

    assert(nus_fs_v3_metadata_commit_durable(&durable,&layout,
        bitmap_image,sizeof bitmap_image,inode_image,sizeof inode_image,
        directory_image,sizeof directory_image,payload,sizeof payload,
        header,sizeof header,0u)==NUS_FS_V3_METADATA_TX_INVALID);
    return 0;
}
