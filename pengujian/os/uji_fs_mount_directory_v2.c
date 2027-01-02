#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/components/09-fs-mount-v2.h"
#include "../../src/runtime/os/components/09-fs-v2-durable-mount.h"
#define BS 512u
#define NB 128u
typedef struct { uint8_t bytes[BS * NB]; int fail_lba; } disk_t;
static int flush_disk(void *ctx) { (void)ctx; return 0; }
static int rd(void *ctx,uint64_t lba,uint64_t n,void *out) {
    disk_t *d=(disk_t *)ctx;
    if(lba>NB || n>NB-lba) return -1;
    memcpy(out,d->bytes+(size_t)lba*BS,(size_t)n*BS); return 0;
}
static int wr(void *ctx,uint64_t lba,uint64_t n,const void *in) {
    disk_t *d=(disk_t *)ctx;
    if((int)lba==d->fail_lba || lba>NB || n>NB-lba) return -1;
    memcpy(d->bytes+(size_t)lba*BS,in,(size_t)n*BS); return 0;
}
int main(void) {
    disk_t disk;
    nus_block_device dev;
    nus_fs_journal_durable_device durable;
    nus_fs_journal_range allowed[2]={{4u,4u},{8u,1u}};
    uint8_t journal_payload[BS*7u], journal_header[BS];
    uint64_t replayed=0u;
    nus_fs_layout layout={0u,1u,1u};
    nus_fs_superblock sb={1u,BS,NB,4u,4u,16u,1u,0u};
    uint8_t bitmap[NB/8u]={0}, mount_scratch[BS], inode_scratch[BS*4u];
    uint8_t dir_scratch[BS];
    nus_fs_inode_v2_slot inode_slots[25], inode_candidate[25];
    nus_fs_inode_v2_table inodes={inode_slots,25u,0u};
    nus_fs_directory_entry dir_entries[8], dir_candidate[8];
    nus_fs_directory_table dirs={dir_entries,8u,0u};
    nus_fs_mount mount;
    uint64_t written=0u;
    nus_fs_inode_v2 root={{1u,0u,1u,1u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY},0u,0u};
    nus_fs_inode_v2 file={{2u,12u,1u,1u,1u,1u,0644u,1u,0u,NUS_FS_NODE_REGULAR},20u,1u};

    memset(&disk,0,sizeof disk); disk.fail_lba=-1; memset(inode_slots,0,sizeof inode_slots);
    dev.context=&disk; dev.total_blocks=NB; dev.block_size=BS;
    dev.read_blocks=rd; dev.write_blocks=wr;
    durable.device=&dev; durable.flush_context=&disk; durable.flush=flush_disk;
    assert(nus_fs_superblock_write(&dev,0u,&sb,mount_scratch,sizeof mount_scratch)==NUS_FS_SB_IO_OK);
    {
        nus_fs_block_bitmap bm;
        assert(nus_fs_block_bitmap_init(&bm,bitmap,sizeof bitmap,NB,sb.data_start)==NUS_FS_BITMAP_OK);
    }
    memcpy(disk.bytes+BS,bitmap,sizeof bitmap);
    inode_slots[0].inode=root; inode_slots[0].occupied=1;
    inode_slots[1].inode=file; inode_slots[1].occupied=1;
    inodes.count=2u;
    assert(nus_fs_inode_v2_table_store(&dev,4u,4u,1u,&inodes,
        inode_scratch,sizeof inode_scratch,&written)==NUS_FS_INODE_V2_IO_OK);
    assert(written==4u);
    assert(nus_fs_directory_record_encode(1u,2u,"catatan.txt",11u,
        disk.bytes+8u*BS,BS)==NUS_FS_DIR_RECORD_OK);

    assert(nus_fs_mount_metadata_v2_with_durable_journal_and_directories(
        &durable,&layout,100u,8u,allowed,2u,journal_payload,
        sizeof journal_payload,journal_header,sizeof journal_header,&replayed,
        8u,1u,bitmap,sizeof bitmap,mount_scratch,sizeof mount_scratch,
        inode_scratch,sizeof inode_scratch,inode_candidate,25u,
        dir_scratch,sizeof dir_scratch,dir_candidate,8u,
        &mount,&inodes,&dirs)==NUS_FS_MOUNT_V2_OK);
    assert(replayed==0u);
    assert(mount.mounted==1 && inodes.count==2u && dirs.count==1u);
    assert(nus_fs_directory_find(&dirs,1u,"catatan.txt",11u)!=0);

    /* Directory location is sourced from validated superblock v2 metadata. */
    {
        nus_fs_superblock_v2 sbv2 = {
            2u, 128u, BS, 2u, 80u, 1u, 24u,
            NB, 1u, 1u, 4u, 4u, 9u, 1u, 0u,
            2u, 88u, 8u, 1u
        };
        assert(nus_fs_mount_metadata_v2_with_superblock_directories(
            &dev, &layout, &sbv2, bitmap, sizeof bitmap,
            mount_scratch, sizeof mount_scratch,
            inode_scratch, sizeof inode_scratch,
            inode_candidate, 25u, dir_scratch, sizeof dir_scratch,
            dir_candidate, 8u, &mount, &inodes, &dirs) ==
            NUS_FS_MOUNT_V2_OK);
        assert(dirs.count == 1u);
        assert(nus_fs_directory_find(&dirs, 1u, "catatan.txt", 11u) != 0);
        sbv2.directory_table_blocks = 0u;
        assert(nus_fs_mount_metadata_v2_with_superblock_directories(
            &dev, &layout, &sbv2, bitmap, sizeof bitmap,
            mount_scratch, sizeof mount_scratch,
            inode_scratch, sizeof inode_scratch,
            inode_candidate, 25u, dir_scratch, sizeof dir_scratch,
            dir_candidate, 8u, &mount, &inodes, &dirs) ==
            NUS_FS_MOUNT_V2_INVALID);
    }

    /* Live output arrays must never double as staging buffers. */
    assert(nus_fs_mount_metadata_v2_with_durable_journal_and_directories(
        &durable,&layout,100u,8u,allowed,2u,journal_payload,
        sizeof journal_payload,journal_header,sizeof journal_header,&replayed,
        8u,1u,bitmap,sizeof bitmap,mount_scratch,sizeof mount_scratch,
        inode_scratch,sizeof inode_scratch,inode_slots,25u,
        dir_scratch,sizeof dir_scratch,dir_candidate,8u,
        &mount,&inodes,&dirs)==NUS_FS_MOUNT_V2_INVALID);
    assert(nus_fs_mount_metadata_v2_with_durable_journal_and_directories(
        &durable,&layout,100u,8u,allowed,2u,journal_payload,
        sizeof journal_payload,journal_header,sizeof journal_header,&replayed,
        8u,1u,bitmap,sizeof bitmap,mount_scratch,sizeof mount_scratch,
        inode_scratch,sizeof inode_scratch,inode_candidate,25u,
        dir_scratch,sizeof dir_scratch,dir_entries,8u,
        &mount,&inodes,&dirs)==NUS_FS_MOUNT_V2_INVALID);

    /* Exercise an actual committed multi-target redo replay: the inode table
       and directory region are both restored before the directory-aware mount. */
    {
        uint8_t batch_payload[BS*5u];
        nus_fs_journal_target targets[2]={{4u,4u,0u},{8u,1u,4u}};
        uint64_t sequence=0u;
        memcpy(batch_payload,disk.bytes+4u*BS,BS*4u);
        assert(nus_fs_directory_record_v2_encode(&inodes,&dirs,
            batch_payload+BS*4u,BS)==NUS_FS_DIR_RECORD_OK);
        disk.fail_lba=4;
        assert(nus_fs_journal_batch_commit_durable(&durable,100u,8u,
            targets,2u,batch_payload,sizeof batch_payload,42u,
            journal_header,sizeof journal_header)==NUS_FS_JOURNAL_DEVICE);
        disk.fail_lba=-1;
        memset(disk.bytes+4u*BS,0,BS*4u);
        memset(disk.bytes+8u*BS,0,BS);
        assert(nus_fs_mount_metadata_v2_with_durable_journal_and_directories(
            &durable,&layout,100u,8u,allowed,2u,journal_payload,
            sizeof journal_payload,journal_header,sizeof journal_header,&replayed,
            8u,1u,bitmap,sizeof bitmap,mount_scratch,sizeof mount_scratch,
            inode_scratch,sizeof inode_scratch,inode_candidate,25u,
            dir_scratch,sizeof dir_scratch,dir_candidate,8u,
            &mount,&inodes,&dirs)==NUS_FS_MOUNT_V2_OK);
        assert(replayed==42u);
        assert(mount.mounted==1 && inodes.count==2u && dirs.count==1u);
        assert(nus_fs_directory_find(&dirs,1u,"catatan.txt",11u)!=0);
        assert(memcmp(disk.bytes+8u*BS,batch_payload+BS*4u,BS)==0);
    }

    /* Corrupt metadata must not replace the previously published directory table. */
    disk.bytes[8u*BS+20u]=1u;
    assert(nus_fs_mount_metadata_v2_with_directories(&dev,&layout,8u,1u,
        bitmap,sizeof bitmap,mount_scratch,sizeof mount_scratch,
        inode_scratch,sizeof inode_scratch,inode_candidate,25u,
        dir_scratch,sizeof dir_scratch,dir_candidate,8u,
        &mount,&inodes,&dirs)==NUS_FS_MOUNT_V2_DIRECTORY);
    assert(dirs.count==1u);
    assert(nus_fs_directory_find(&dirs,1u,"catatan.txt",11u)!=0);

    /* Full v2 mount reads LBA-0 superblock itself, recovers first, then
       publishes bitmap/inodes/directories as one validated mount result. */
    {
        disk_t full_disk;
        nus_block_device full_dev;
        nus_fs_journal_durable_device full_durable;
        nus_fs_superblock_v2 full_sb = {
            2u,128u,BS,2u,80u,1u,24u,
            NB,1u,1u,4u,4u,19u,1u,0u,
            2u,88u,8u,11u
        };
        uint8_t full_bitmap[NB/8u]={0u};
        uint8_t full_super_scratch[BS], full_inode_scratch[BS*4u];
        uint8_t full_journal_payload[BS*7u], full_journal_header[BS];
        uint8_t full_dir_scratch[BS*11u];
        nus_fs_inode_v2_slot full_slots[25], full_candidate_slots[25];
        nus_fs_inode_v2_table full_inodes={full_slots,25u,0u};
        nus_fs_directory_entry full_entries[64], full_candidate_entries[64];
        nus_fs_directory_table full_dirs={full_entries,64u,0u};
        nus_fs_v2_mount full_mount;
        nus_fs_journal_range full_allowed[3]={{1u,1u},{4u,4u},{8u,11u}};
        uint64_t full_replayed=99u, full_written=0u;
        nus_fs_inode_v2 full_root={
            {1u,0u,1u,1u,0u,0u,0755u,2u,0u,NUS_FS_NODE_DIRECTORY},0u,0u
        };
        nus_fs_inode_v2 full_file={
            {2u,12u,1u,1u,1u,1u,0644u,1u,0u,NUS_FS_NODE_REGULAR},20u,1u
        };
        nus_fs_block_bitmap full_bm;
        memset(&full_disk,0,sizeof full_disk);
        full_disk.fail_lba=-1;
        full_dev.context=&full_disk; full_dev.total_blocks=NB;
        full_dev.block_size=BS; full_dev.read_blocks=rd; full_dev.write_blocks=wr;
        full_durable.device=&full_dev; full_durable.flush_context=&full_disk;
        full_durable.flush=flush_disk;
        assert(nus_fs_superblock_v2_encode(&full_sb,full_disk.bytes,BS)==NUS_FS_SB_V2_OK);
        assert(nus_fs_block_bitmap_init(&full_bm,full_bitmap,sizeof full_bitmap,
            NB,full_sb.data_start)==NUS_FS_BITMAP_OK);
        memcpy(full_disk.bytes+BS,full_bitmap,sizeof full_bitmap);
        memset(full_slots,0,sizeof full_slots);
        full_slots[0].inode=full_root; full_slots[0].occupied=1;
        full_slots[1].inode=full_file; full_slots[1].occupied=1;
        full_inodes.count=2u;
        assert(nus_fs_inode_v2_table_store(&full_dev,4u,4u,1u,&full_inodes,
            full_inode_scratch,sizeof full_inode_scratch,&full_written)==NUS_FS_INODE_V2_IO_OK);
        assert(full_written==4u);
        assert(nus_fs_directory_table_init(&full_dirs,full_entries,64u)==NUS_FS_DIR_OK);
        assert(nus_fs_directory_insert(&full_dirs,1u,2u,"catatan.txt",11u)==NUS_FS_DIR_OK);
        assert(nus_fs_directory_record_v2_encode(&full_inodes,&full_dirs,
            full_disk.bytes+8u*BS,sizeof full_dir_scratch)==NUS_FS_DIR_RECORD_OK);
        assert(nus_fs_mount_v2_durable_with_directories(
            &full_durable,100u,8u,full_allowed,3u,
            full_journal_payload,sizeof full_journal_payload,
            full_journal_header,sizeof full_journal_header,&full_replayed,
            full_bitmap,sizeof full_bitmap,full_super_scratch,sizeof full_super_scratch,
            full_inode_scratch,sizeof full_inode_scratch,
            full_candidate_slots,25u,full_dir_scratch,sizeof full_dir_scratch,
            full_candidate_entries,64u,&full_mount,&full_inodes,&full_dirs)
            ==NUS_FS_V2_FULL_MOUNT_OK);
        assert(full_replayed==0u && full_mount.mounted==1);
        assert(full_inodes.count==2u && full_dirs.count==1u);
        assert(nus_fs_directory_find(&full_dirs,1u,"catatan.txt",11u)!=0);

        /* Legacy v1 journal recovery uses the larger payload scratch buffer,
           not the one-block header buffer. Simulate crash after COMMITTED. */
        full_disk.fail_lba=4;
        assert(nus_fs_journal_commit_durable(&full_durable,100u,12u,4u,4u,
            full_disk.bytes+4u*BS,BS*4u,56u,
            full_journal_header,sizeof full_journal_header)==NUS_FS_JOURNAL_DEVICE);
        full_disk.fail_lba=-1;
        memset(full_disk.bytes+4u*BS,0,BS*4u);
        assert(nus_fs_mount_v2_durable_with_directories(
            &full_durable,100u,12u,full_allowed,3u,
            full_journal_payload,sizeof full_journal_payload,
            full_journal_header,sizeof full_journal_header,&full_replayed,
            full_bitmap,sizeof full_bitmap,full_super_scratch,sizeof full_super_scratch,
            full_inode_scratch,sizeof full_inode_scratch,
            full_candidate_slots,25u,full_dir_scratch,sizeof full_dir_scratch,
            full_candidate_entries,64u,&full_mount,&full_inodes,&full_dirs)
            ==NUS_FS_V2_FULL_MOUNT_OK);
        assert(full_replayed==56u && full_inodes.count==2u);

        /* Journal reservations cannot overlap the superblock or filesystem
           metadata, and replay allow-lists cannot authorize arbitrary LBAs. */
        {
            nus_fs_journal_range bad_allowed[1]={{0u,1u}};
            assert(nus_fs_mount_v2_durable_with_directories(
                &full_durable,100u,12u,bad_allowed,1u,
                full_journal_payload,sizeof full_journal_payload,
                full_journal_header,sizeof full_journal_header,&full_replayed,
                full_bitmap,sizeof full_bitmap,full_super_scratch,sizeof full_super_scratch,
                full_inode_scratch,sizeof full_inode_scratch,
                full_candidate_slots,25u,full_dir_scratch,sizeof full_dir_scratch,
                full_candidate_entries,64u,&full_mount,&full_inodes,&full_dirs)
                ==NUS_FS_V2_FULL_MOUNT_INVALID);
            assert(nus_fs_mount_v2_durable_with_directories(
                &full_durable,8u,12u,full_allowed,3u,
                full_journal_payload,sizeof full_journal_payload,
                full_journal_header,sizeof full_journal_header,&full_replayed,
                full_bitmap,sizeof full_bitmap,full_super_scratch,sizeof full_super_scratch,
                full_inode_scratch,sizeof full_inode_scratch,
                full_candidate_slots,25u,full_dir_scratch,sizeof full_dir_scratch,
                full_candidate_entries,64u,&full_mount,&full_inodes,&full_dirs)
                ==NUS_FS_V2_FULL_MOUNT_INVALID);
        }
    }

    return 0;
}
