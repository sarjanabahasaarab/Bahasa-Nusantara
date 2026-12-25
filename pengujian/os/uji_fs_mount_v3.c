#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-mount-v3.h"
#define BS 512u
#define NB 4096u
#define INODE_BLOCKS 2u
#define DIR_BLOCKS 11u
#define JOURNAL_BLOCKS 12u
typedef struct { uint8_t bytes[BS * NB]; int fail_lba; unsigned flushes; } disk_t;

static int disk_read(void *context,uint64_t lba,uint64_t count,void *out) {
    disk_t *disk=(disk_t *)context;
    if(lba>NB||count>NB-lba)return -1;
    memcpy(out,disk->bytes+(size_t)lba*BS,(size_t)count*BS);
    return 0;
}
static int disk_write(void *context,uint64_t lba,uint64_t count,const void *in) {
    disk_t *disk=(disk_t *)context;
    if((int)lba==disk->fail_lba||lba>NB||count>NB-lba)return -1;
    memcpy(disk->bytes+(size_t)lba*BS,in,(size_t)count*BS);
    return 0;
}
static int disk_flush(void *context) {
    disk_t *disk=(disk_t *)context;
    ++disk->flushes;
    return 0;
}
static void put16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void put64(uint8_t *p,uint64_t v){for(unsigned i=0u;i<8u;++i)p[i]=(uint8_t)(v>>(i*8u));}
static void make_record(uint8_t *p,uint64_t parent,uint64_t child,
                        const char *name,size_t length) {
    memset(p,0,NUS_FS_DIRECTORY_RECORD_BYTES);
    put64(p,parent);put64(p+8u,child);put16(p+16u,(uint16_t)length);
    memcpy(p+24u,name,length);
}
static void initialize_disk(disk_t *disk,nus_fs_v3_format_layout *layout) {
    uint8_t bitmap[NB/8u];
    uint8_t inode_bytes[INODE_BLOCKS*BS];
    uint8_t directory_bytes[DIR_BLOCKS*BS];
    nus_fs_block_bitmap allocator;
    nus_fs_inode_v2 root={{1u,0u,0u,0u,0u,0u,0755u,1u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 file={{2u,8u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},0u,0u};
    nus_fs_data_extent data_extent={0u,0u,1u};
    uint8_t extent_map[BS]={0};
    size_t extent_map_bytes=0u;
    uint64_t map_lba=0u,data_lba=0u;
    memset(disk,0,sizeof *disk);disk->fail_lba=-1;
    assert(nus_fs_v3_format_plan_create(NB,BS,INODE_BLOCKS,
        JOURNAL_BLOCKS,1u,layout)==NUS_FS_V3_PLAN_OK);
    assert(layout->directory_blocks==DIR_BLOCKS);
    assert(nus_fs_superblock_v3_encode(layout,disk->bytes,BS)==NUS_FS_SB_V3_OK);
    assert(nus_fs_block_bitmap_init(&allocator,bitmap,sizeof bitmap,NB,
        layout->data_start)==NUS_FS_BITMAP_OK);
    assert(nus_fs_block_allocate(&allocator,&map_lba)==NUS_FS_BITMAP_OK);
    assert(nus_fs_block_allocate(&allocator,&data_lba)==NUS_FS_BITMAP_OK);
    assert(map_lba==layout->data_start&&data_lba==layout->data_start+1u);
    file.extent_map_lba=map_lba;file.extent_map_blocks=1u;
    data_extent.physical_lba=data_lba;
    assert(nus_fs_extent_map_encode(&data_extent,1u,extent_map,
        sizeof extent_map,&extent_map_bytes)==NUS_FS_EXTENT_MAP_OK);
    memcpy(disk->bytes+(size_t)map_lba*BS,extent_map,sizeof extent_map);
    memset(disk->bytes+(size_t)data_lba*BS,0xD7,BS);
    memcpy(disk->bytes+(size_t)layout->bitmap_start*BS,bitmap,sizeof bitmap);
    memset(inode_bytes,0,sizeof inode_bytes);
    assert(nus_fs_inode_v2_encode(&root,inode_bytes,sizeof inode_bytes)==NUS_FS_INODE_V2_OK);
    assert(nus_fs_inode_v2_encode(&file,inode_bytes+NUS_FS_INODE_V2_RECORD_BYTES,
        sizeof inode_bytes-NUS_FS_INODE_V2_RECORD_BYTES)==NUS_FS_INODE_V2_OK);
    memcpy(disk->bytes+(size_t)layout->inode_table_start*BS,inode_bytes,sizeof inode_bytes);
    memset(directory_bytes,0,sizeof directory_bytes);
    make_record(directory_bytes,1u,2u,"file.txt",8u);
    memcpy(disk->bytes+(size_t)layout->directory_start*BS,
        directory_bytes,sizeof directory_bytes);
}
static nus_fs_v3_mount_result mount_disk(
    disk_t *disk,nus_fs_v3_mount *mount,nus_fs_inode_v2_table *inodes,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_directory_entries,
    uint8_t *journal_payload,uint8_t *journal_header,uint8_t *bitmap,
    uint8_t *io,uint8_t *inode_scratch,uint8_t *directory_scratch,
    uint8_t *extent_map_scratch,nus_fs_data_extent *extent_scratch,
    uint8_t *extent_claim_bitmap,uint64_t *sequence) {
    nus_block_device device={disk,NB,BS,disk_read,disk_write};
    nus_fs_journal_durable_device durable={&device,disk,disk_flush};
    return nus_fs_mount_v3_durable(&durable,
        journal_payload,(JOURNAL_BLOCKS-1u)*BS,
        journal_header,BS,bitmap,NB/8u,io,BS,
        inode_scratch,INODE_BLOCKS*BS,directory_scratch,DIR_BLOCKS*BS,
        extent_map_scratch,BS,extent_scratch,8u,extent_claim_bitmap,NB/8u,
        mount,inodes,candidate_inode_slots,inodes->capacity,
        directories,candidate_directory_entries,directories->capacity,sequence);
}
int main(void) {
    disk_t disk;
    nus_fs_v3_format_layout layout;
    nus_fs_v3_mount mounted,before_mount;
    nus_fs_inode_v2_slot live_slots[16],candidate_slots[16],before_slots[16];
    nus_fs_inode_v2_table inodes={live_slots,16u,0u};
    nus_fs_directory_entry live_entries[64],candidate_entries[64],before_entries[64];
    nus_fs_directory_table directories;
    uint8_t journal_payload[(JOURNAL_BLOCKS-1u)*BS],journal_header[BS];
    uint8_t bitmap[NB/8u],io[BS],inode_scratch[INODE_BLOCKS*BS];
    uint8_t directory_scratch[DIR_BLOCKS*BS];
    uint8_t extent_map_scratch[BS],extent_claim_bitmap[NB/8u];
    nus_fs_data_extent extent_scratch[8];
    uint64_t sequence=99u;

    initialize_disk(&disk,&layout);
    memset(&mounted,0xA5,sizeof mounted);
    memset(live_slots,0x5A,sizeof live_slots);
    assert(nus_fs_directory_table_init(&directories,live_entries,64u)==NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories,77u,88u,"sentinel",8u)==NUS_FS_DIR_OK);
    assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
        candidate_entries,journal_payload,journal_header,bitmap,io,
        inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_OK);
    assert(mounted.mounted==1&&mounted.layout.data_start==layout.data_start);
    assert(mounted.allocator.first_allocatable_block==layout.data_start);
    assert(inodes.count==2u&&directories.count==1u&&sequence==0u);
    assert(nus_fs_directory_find(&directories,1u,"file.txt",8u)!=0);

    /* A corrupt directory record must not publish any live output. */
    before_mount=mounted;memcpy(before_slots,live_slots,sizeof live_slots);
    memcpy(before_entries,live_entries,sizeof live_entries);sequence=123u;
    disk.bytes[(size_t)layout.directory_start*BS+20u]=1u;
    assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
        candidate_entries,journal_payload,journal_header,bitmap,io,
        inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_DIRECTORY);
    assert(memcmp(&mounted,&before_mount,sizeof mounted)==0);
    assert(memcmp(live_slots,before_slots,sizeof live_slots)==0);
    assert(memcmp(live_entries,before_entries,sizeof live_entries)==0);
    assert(sequence==123u);
    disk.bytes[(size_t)layout.directory_start*BS+20u]=0u;

    /* Reserved metadata bits in the bitmap are mandatory. */
    disk.bytes[(size_t)layout.bitmap_start*BS]&=(uint8_t)~1u;
    assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
        candidate_entries,journal_payload,journal_header,bitmap,io,
        inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_BITMAP_CORRUPT);
    assert(memcmp(&mounted,&before_mount,sizeof mounted)==0);
    disk.bytes[(size_t)layout.bitmap_start*BS]|=1u;

    /* Extent-map metadata and file-data extents must be allocated, in-range,
       data-region-only, and globally non-overlapping. */
    {
        uint8_t encoded_inode[NUS_FS_INODE_V2_RECORD_BYTES];
        nus_fs_inode_v2 invalid_map_pointer = {
            {2u,8u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},
            layout.data_start-1u,1u
        };
        assert(nus_fs_inode_v2_encode(&invalid_map_pointer,encoded_inode,
            sizeof encoded_inode)==NUS_FS_INODE_V2_OK);
        memcpy(disk.bytes+(size_t)layout.inode_table_start*BS+
            NUS_FS_INODE_V2_RECORD_BYTES,encoded_inode,sizeof encoded_inode);
        assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
            candidate_entries,journal_payload,journal_header,bitmap,io,
            inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,
            extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_EXTENT_MAP);
        assert(memcmp(&mounted,&before_mount,sizeof mounted)==0);

        {
            nus_fs_data_extent bad={0u,layout.data_start+2u,1u};
            uint8_t map[BS]={0}; size_t written=0u;
            nus_fs_inode_v2 valid_pointer = {
                {2u,8u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},
                layout.data_start,1u
            };
            assert(nus_fs_inode_v2_encode(&valid_pointer,encoded_inode,
                sizeof encoded_inode)==NUS_FS_INODE_V2_OK);
            memcpy(disk.bytes+(size_t)layout.inode_table_start*BS+
                NUS_FS_INODE_V2_RECORD_BYTES,encoded_inode,sizeof encoded_inode);
            assert(nus_fs_extent_map_encode(&bad,1u,map,sizeof map,&written)==
                NUS_FS_EXTENT_MAP_OK);
            memcpy(disk.bytes+(size_t)layout.data_start*BS,map,sizeof map);
            assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
                candidate_entries,journal_payload,journal_header,bitmap,io,
                inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,
                extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_EXTENT_MAP);
            assert(memcmp(&mounted,&before_mount,sizeof mounted)==0);

            bad.physical_lba=layout.bitmap_start;
            assert(nus_fs_extent_map_encode(&bad,1u,map,sizeof map,&written)==
                NUS_FS_EXTENT_MAP_OK);
            memcpy(disk.bytes+(size_t)layout.data_start*BS,map,sizeof map);
            assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
                candidate_entries,journal_payload,journal_header,bitmap,io,
                inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,
                extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_EXTENT_MAP);

            bad.physical_lba=layout.data_start;
            assert(nus_fs_extent_map_encode(&bad,1u,map,sizeof map,&written)==
                NUS_FS_EXTENT_MAP_OK);
            memcpy(disk.bytes+(size_t)layout.data_start*BS,map,sizeof map);
            assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
                candidate_entries,journal_payload,journal_header,bitmap,io,
                inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,
                extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_EXTENT_MAP);

            nus_fs_inode_v2 missing_map = {
                {2u,8u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},0u,0u
            };
            assert(nus_fs_inode_v2_encode(&missing_map,encoded_inode,
                sizeof encoded_inode)==NUS_FS_INODE_V2_OK);
            memcpy(disk.bytes+(size_t)layout.inode_table_start*BS+
                NUS_FS_INODE_V2_RECORD_BYTES,encoded_inode,sizeof encoded_inode);
            assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
                candidate_entries,journal_payload,journal_header,bitmap,io,
                inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,
                extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_EXTENT_MAP);
            assert(memcmp(&mounted,&before_mount,sizeof mounted)==0);
        }
        {
            nus_fs_inode_v2 valid = {
                {2u,8u,0u,0u,0u,0u,0644u,1u,0u,NUS_FS_NODE_REGULAR},
                layout.data_start,1u
            };
            nus_fs_data_extent valid_extent={0u,layout.data_start+1u,1u};
            uint8_t map[BS]={0}; size_t written=0u;
            assert(nus_fs_inode_v2_encode(&valid,encoded_inode,
                sizeof encoded_inode)==NUS_FS_INODE_V2_OK);
            memcpy(disk.bytes+(size_t)layout.inode_table_start*BS+
                NUS_FS_INODE_V2_RECORD_BYTES,encoded_inode,sizeof encoded_inode);
            assert(nus_fs_extent_map_encode(&valid_extent,1u,map,sizeof map,
                &written)==NUS_FS_EXTENT_MAP_OK);
            memcpy(disk.bytes+(size_t)layout.data_start*BS,map,sizeof map);
        }
    }

    /* A committed journal may not replay into the superblock at partition LBA 0. */
    {
        nus_block_device device={&disk,NB,BS,disk_read,disk_write};
        nus_fs_journal_durable_device durable={&device,&disk,disk_flush};
        nus_fs_journal_target target={0u,1u,0u};
        uint8_t payload[BS];memset(payload,0xEE,sizeof payload);
        disk.fail_lba=0;
        assert(nus_fs_journal_batch_commit_durable(&durable,layout.journal_start,
            layout.journal_blocks,&target,1u,payload,sizeof payload,41u,
            journal_header,sizeof journal_header)==NUS_FS_JOURNAL_DEVICE);
        disk.fail_lba=-1;
        assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
            candidate_entries,journal_payload,journal_header,bitmap,io,
            inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_JOURNAL_RECOVERY);
        assert(memcmp(&mounted,&before_mount,sizeof mounted)==0);
        memset(disk.bytes+(size_t)layout.journal_start*BS,0,
            (size_t)layout.journal_blocks*BS);
    }

    /* A v1 or unknown journal header is not treated as an empty v2 journal. */
    memcpy(disk.bytes+(size_t)layout.journal_start*BS,"NUSJNL01",8u);
    assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
        candidate_entries,journal_payload,journal_header,bitmap,io,
        inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_JOURNAL_RECOVERY);
    assert(memcmp(&mounted,&before_mount,sizeof mounted)==0);
    memset(disk.bytes+(size_t)layout.journal_start*BS,0,
        (size_t)layout.journal_blocks*BS);

    /* A valid committed directory transaction is replayed before namespace load. */
    {
        nus_block_device device={&disk,NB,BS,disk_read,disk_write};
        nus_fs_journal_durable_device durable={&device,&disk,disk_flush};
        nus_fs_journal_target target={layout.directory_start,layout.directory_blocks,0u};
        uint8_t directory_payload[DIR_BLOCKS*BS]={0};
        make_record(directory_payload,1u,2u,"recovered",9u);
        disk.fail_lba=(int)layout.directory_start;
        assert(nus_fs_journal_batch_commit_durable(&durable,layout.journal_start,
            layout.journal_blocks,&target,1u,directory_payload,
            sizeof directory_payload,42u,journal_header,sizeof journal_header)==
            NUS_FS_JOURNAL_DEVICE);
        disk.fail_lba=-1;sequence=0u;
        assert(mount_disk(&disk,&mounted,&inodes,candidate_slots,&directories,
            candidate_entries,journal_payload,journal_header,bitmap,io,
            inode_scratch,directory_scratch,extent_map_scratch,extent_scratch,extent_claim_bitmap,&sequence)==NUS_FS_V3_MOUNT_OK);
        assert(sequence==42u&&directories.count==1u);
        assert(nus_fs_directory_find(&directories,1u,"recovered",9u)!=0);
    }
    return 0;
}
