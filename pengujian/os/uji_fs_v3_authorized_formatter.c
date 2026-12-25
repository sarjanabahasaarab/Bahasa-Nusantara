#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "09-fs-v3-formatter.h"
#include "09-fs-mount-v3.h"

#define BS 512u
#define NB 256u
#define JOURNAL_BLOCKS 20u
#define BITMAP_BYTES ((NB + 7u) / 8u)
#define INODE_BYTES (2u * BS)
#define DIRECTORY_BYTES (11u * BS)
#define PAYLOAD_BYTES (14u * BS)
#define JOURNAL_BYTES (JOURNAL_BLOCKS * BS)

typedef struct {
    uint8_t bytes[NB * BS];
    uint64_t fail_write_lba;
    int fail_write;
    unsigned flushes;
    unsigned writes;
} mock_disk;

static int mock_read(void *context,uint64_t lba,uint64_t blocks,void *buffer) {
    mock_disk *disk=(mock_disk *)context;
    if(lba>NB||blocks>NB-lba)return -1;
    memcpy(buffer,disk->bytes+(size_t)lba*BS,(size_t)blocks*BS);
    return 0;
}
static int mock_write(void *context,uint64_t lba,uint64_t blocks,const void *buffer) {
    mock_disk *disk=(mock_disk *)context;
    ++disk->writes;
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
    mock_disk disk;
    nus_block_device device={&disk,NB,BS,mock_read,mock_write};
    nus_fs_journal_durable_device durable={&device,&disk,mock_flush};
    nus_fs_v3_format_layout layout,too_small;
    nus_fs_v3_format_target target={2048u,NB,BS,{0}};
    nus_fs_v3_format_authorization auth={2048u,NB,BS,{0},
        NUS_FS_V3_FORMAT_CONFIRMATION};
    uint8_t bitmap[BS],inode_image[INODE_BYTES],directory[DIRECTORY_BYTES];
    uint8_t payload[PAYLOAD_BYTES],journal_header[BS],superblock[BS];
    nus_fs_v3_format_workspace workspace={
        bitmap,sizeof bitmap,inode_image,sizeof inode_image,
        directory,sizeof directory,payload,sizeof payload,
        journal_header,sizeof journal_header,superblock,sizeof superblock
    };
    nus_fs_v3_format_authorization wrong_auth;
    nus_fs_v3_format_workspace aliased_workspace;
    nus_fs_v3_mount mounted={0};
    nus_fs_inode_v2_slot inode_slots[INODE_BYTES/80u];
    nus_fs_inode_v2_slot candidate_inode_slots[INODE_BYTES/80u];
    nus_fs_inode_v2_table inode_table={inode_slots,
        sizeof inode_slots/sizeof inode_slots[0],0u};
    nus_fs_directory_entry directory_entries[64],candidate_directory_entries[64];
    nus_fs_directory_table directories={directory_entries,64u,0u};
    uint8_t mount_journal_payload[JOURNAL_BYTES];
    uint8_t mount_journal_header[BS],mount_bitmap[BITMAP_BYTES];
    uint8_t mount_io[BS],mount_inode[INODE_BYTES],mount_directory[DIRECTORY_BYTES];
    uint8_t mount_extent_map[BS],claim_bitmap[BITMAP_BYTES];
    nus_fs_data_extent extent_scratch[1];
    uint64_t replayed=77u;
    unsigned writes_before,flushes_before;

    memset(&disk,0,sizeof disk);
    memset(disk.bytes,0xA5,sizeof disk.bytes);
    for(size_t i=0u;i<sizeof target.device_identity;++i)
        target.device_identity[i]=(uint8_t)(i+1u);
    memcpy(auth.confirmed_device_identity,target.device_identity,
        sizeof target.device_identity);
    assert(nus_fs_v3_format_plan_create(NB,BS,2u,JOURNAL_BLOCKS,1u,&layout)==
        NUS_FS_V3_PLAN_OK);
    assert(nus_fs_v3_format_plan_create(NB,BS,2u,12u,1u,&too_small)==
        NUS_FS_V3_PLAN_OK);

    /* Missing confirmation and mismatched device identity do not write. */
    wrong_auth=auth;
    wrong_auth.confirmation[0]='X';
    writes_before=disk.writes;
    assert(nus_fs_format_v3_durable(&durable,&target,&wrong_auth,&layout,
        &workspace)==NUS_FS_V3_FORMAT_NOT_AUTHORIZED);
    assert(disk.writes==writes_before);
    wrong_auth=auth;
    wrong_auth.confirmed_device_identity[0]^=0xFFu;
    assert(nus_fs_format_v3_durable(&durable,&target,&wrong_auth,&layout,
        &workspace)==NUS_FS_V3_FORMAT_NOT_AUTHORIZED);
    assert(disk.writes==writes_before);

    /* Insufficient journal capacity is rejected before the first write. */
    assert(nus_fs_format_v3_durable(&durable,&target,&auth,&too_small,
        &workspace)==NUS_FS_V3_FORMAT_CAPACITY);
    assert(disk.writes==writes_before);

    aliased_workspace=workspace;
    aliased_workspace.superblock_block_scratch=bitmap;
    assert(nus_fs_format_v3_durable(&durable,&target,&auth,&layout,
        &aliased_workspace)==NUS_FS_V3_FORMAT_ALIAS);
    assert(disk.writes==writes_before);

    /*
     * Workspace images must not alias control structures that are read
     * after workspace initialization. Reject before mutating layout/auth.
     */
    aliased_workspace=workspace;
    aliased_workspace.bitmap_image=(uint8_t *)&layout;
    aliased_workspace.bitmap_image_capacity=sizeof bitmap;
    writes_before=disk.writes;
    {
        nus_fs_v3_format_layout layout_before=layout;
        assert(nus_fs_format_v3_durable(&durable,&target,&auth,&layout,
            &aliased_workspace)==NUS_FS_V3_FORMAT_ALIAS);
        assert(disk.writes==writes_before);
        assert(memcmp(&layout,&layout_before,sizeof layout)==0);
    }
    aliased_workspace=workspace;
    aliased_workspace.metadata_payload_scratch=(uint8_t *)&auth;
    aliased_workspace.metadata_payload_capacity=sizeof payload;
    assert(nus_fs_format_v3_durable(&durable,&target,&auth,&layout,
        &aliased_workspace)==NUS_FS_V3_FORMAT_ALIAS);
    assert(disk.writes==writes_before);

    /* A superblock publication failure leaves the volume unmountable. */
    disk.fail_write=1;disk.fail_write_lba=0u;
    assert(nus_fs_format_v3_durable(&durable,&target,&auth,&layout,
        &workspace)==NUS_FS_V3_FORMAT_DEVICE);
    assert(memcmp(disk.bytes,"NUSFS003",8u)!=0);
    disk.fail_write=0;

    /* A repeat of the explicitly authorized format completes safely. */
    assert(nus_fs_format_v3_durable(&durable,&target,&auth,&layout,
        &workspace)==NUS_FS_V3_FORMAT_OK);
    assert(memcmp(disk.bytes,"NUSFS003",8u)==0);
    assert(memcmp(disk.bytes+(size_t)layout.journal_start*BS,
        "NUSJNB02",8u)!=0);
    assert(disk.flushes>=10u);

    /* The resulting volume mounts and exposes its root directory inode. */
    assert(nus_fs_directory_table_init(&directories,directory_entries,64u)==
        NUS_FS_DIR_OK);
    flushes_before=disk.flushes;
    assert(nus_fs_mount_v3_durable(&durable,
        mount_journal_payload,sizeof mount_journal_payload,
        mount_journal_header,sizeof mount_journal_header,
        mount_bitmap,sizeof mount_bitmap,
        mount_io,sizeof mount_io,
        mount_inode,sizeof mount_inode,
        mount_directory,sizeof mount_directory,
        mount_extent_map,sizeof mount_extent_map,
        extent_scratch,1u,
        claim_bitmap,sizeof claim_bitmap,
        &mounted,&inode_table,candidate_inode_slots,
        inode_table.capacity,
        &directories,candidate_directory_entries,64u,
        &replayed)==NUS_FS_V3_MOUNT_OK);
    assert(mounted.mounted==1);
    assert(mounted.layout.root_inode==1u);
    assert(inode_table.count==1u);
    assert(inode_table.slots[0].occupied==1);
    assert(inode_table.slots[0].inode.metadata.type==NUS_FS_NODE_DIRECTORY);
    assert(directories.count==0u);
    assert(replayed==0u);
    assert(disk.flushes==flushes_before);

    /* Wrong partition geometry is rejected before any write. */
    {
        nus_fs_v3_format_target wrong_target=target;
        wrong_target.partition_start_lba+=1u;
        writes_before=disk.writes;
        assert(nus_fs_format_v3_durable(&durable,&wrong_target,&auth,&layout,
            &workspace)==NUS_FS_V3_FORMAT_NOT_AUTHORIZED);
        assert(disk.writes==writes_before);
    }
    return 0;
}
