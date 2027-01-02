#include "09-fs-v2-durable-mount.h"
#include <string.h>
#include <stdint.h>

static uint64_t full_mount_le64(const uint8_t *p) {
    uint64_t value=0u;
    for (unsigned i=0u;i<8u;++i) value|=(uint64_t)p[i]<<(i*8u);
    return value;
}

static int full_mount_range_contains(const nus_fs_journal_range *ranges,
                                     size_t count, uint64_t lba,
                                     uint64_t blocks) {
    if (ranges==0 || blocks==0u) return 0;
    for (size_t i=0u;i<count;++i) {
        if (ranges[i].block_count!=0u &&
            lba>=ranges[i].start_lba &&
            lba-ranges[i].start_lba<=ranges[i].block_count &&
            blocks<=ranges[i].block_count-(lba-ranges[i].start_lba))
            return 1;
    }
    return 0;
}

static int full_mount_region_contains(uint64_t region_lba,
                                         uint64_t region_blocks,
                                         uint64_t lba, uint64_t blocks) {
    return blocks!=0u && lba>=region_lba &&
        lba-region_lba<=region_blocks &&
        blocks<=region_blocks-(lba-region_lba);
}

static int full_mount_regions_overlap(uint64_t a, uint64_t an,
                                         uint64_t b, uint64_t bn) {
    return an!=0u && bn!=0u && a<b+bn && b<a+an;
}

static int full_mount_overlap(const void *a, size_t an,
                              const void *b, size_t bn) {
    uintptr_t x=(uintptr_t)a, y=(uintptr_t)b;
    if (an>UINTPTR_MAX-x || bn>UINTPTR_MAX-y) return 1;
    return x<y+bn && y<x+an;
}

nus_fs_v2_full_mount_result nus_fs_mount_v2_durable_with_directories(
    const nus_fs_journal_durable_device *durable,
    uint64_t journal_lba, uint64_t journal_blocks,
    const nus_fs_journal_range *allowed_ranges, size_t allowed_range_count,
    uint8_t *journal_payload_scratch, size_t journal_payload_capacity,
    uint8_t *journal_header_scratch, size_t journal_header_capacity,
    uint64_t *replayed_sequence,
    uint8_t *bitmap_buffer, size_t bitmap_capacity,
    uint8_t *superblock_scratch, size_t superblock_scratch_capacity,
    uint8_t *inode_scratch, size_t inode_scratch_capacity,
    nus_fs_inode_v2_slot *candidate_inode_slots,
    size_t candidate_inode_capacity,
    uint8_t *directory_scratch, size_t directory_scratch_capacity,
    nus_fs_directory_entry *candidate_directory_entries,
    size_t candidate_directory_capacity,
    nus_fs_v2_mount *mount_output,
    nus_fs_inode_v2_table *inode_table,
    nus_fs_directory_table *directories) {
    static const uint8_t batch_magic[8]={'N','U','S','J','N','B','0','2'};
    static const uint8_t v1_magic[8]={'N','U','S','J','N','L','0','1'};
    const nus_block_device *device;
    nus_fs_superblock_v2 superblock;
    nus_fs_v2_mount completed_mount;
    nus_fs_inode_v2_table completed_inodes;
    nus_fs_directory_table completed_directories;
    uint64_t completed_sequence=0u, directory_blocks_read=0u;
    nus_fs_journal_result journal_result;

    if (durable==0 || durable->device==0 || durable->flush==0 ||
        durable->device->read_blocks==0 || durable->device->block_size==0u ||
        durable->device->total_blocks==0u || replayed_sequence==0 ||
        journal_payload_scratch==0 || journal_header_scratch==0 ||
        bitmap_buffer==0 || superblock_scratch==0 || inode_scratch==0 ||
        candidate_inode_slots==0 || directory_scratch==0 ||
        candidate_directory_entries==0 || mount_output==0 ||
        inode_table==0 || inode_table->slots==0 || inode_table->capacity==0u ||
        directories==0 || directories->entries==0 || directories->capacity==0u ||
        superblock_scratch_capacity<durable->device->block_size ||
        journal_header_capacity<durable->device->block_size ||
        inode_table->capacity>SIZE_MAX/sizeof(*inode_table->slots) ||
        directories->capacity>SIZE_MAX/sizeof(*directories->entries) ||
        candidate_inode_capacity<inode_table->capacity ||
        candidate_directory_capacity<directories->capacity ||
        candidate_inode_capacity>SIZE_MAX/sizeof(*candidate_inode_slots) ||
        candidate_directory_capacity>SIZE_MAX/sizeof(*candidate_directory_entries) ||
        full_mount_overlap(inode_table->slots,
            inode_table->capacity*sizeof(*inode_table->slots),
            candidate_inode_slots,
            candidate_inode_capacity*sizeof(*candidate_inode_slots)) ||
        full_mount_overlap(directories->entries,
            directories->capacity*sizeof(*directories->entries),
            candidate_directory_entries,
            candidate_directory_capacity*sizeof(*candidate_directory_entries)))
        return NUS_FS_V2_FULL_MOUNT_INVALID;

    device=durable->device;
    if (nus_block_device_read(device,0u,1u,superblock_scratch,
            superblock_scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_V2_FULL_MOUNT_SUPERBLOCK_IO;
    if (nus_fs_superblock_v2_decode(superblock_scratch,device->block_size,
            &superblock)!=NUS_FS_SB_V2_OK)
        return NUS_FS_V2_FULL_MOUNT_FORMAT;
    if (superblock.block_size!=device->block_size ||
        superblock.total_blocks!=device->total_blocks ||
        superblock.directory_table_start==0u ||
        superblock.directory_table_blocks==0u)
        return NUS_FS_V2_FULL_MOUNT_FORMAT;

    /* A v2 batch journal is replayed only through the caller's target allow-list.
       Legacy v1 redo records remain supported for existing installations. */
    if (journal_blocks<2u || journal_lba>=device->total_blocks ||
        journal_blocks>device->total_blocks-journal_lba ||
        full_mount_regions_overlap(journal_lba,journal_blocks,0u,1u) ||
        full_mount_regions_overlap(journal_lba,journal_blocks,
            superblock.bitmap_start,superblock.bitmap_blocks) ||
        full_mount_regions_overlap(journal_lba,journal_blocks,
            superblock.inode_table_start,superblock.inode_table_blocks) ||
        full_mount_regions_overlap(journal_lba,journal_blocks,
            superblock.directory_table_start,superblock.directory_table_blocks) ||
        (allowed_range_count!=0u && allowed_ranges==0))
        return NUS_FS_V2_FULL_MOUNT_INVALID;
    for (size_t i=0u;i<allowed_range_count;++i) {
        const nus_fs_journal_range *range=&allowed_ranges[i];
        int metadata_range;
        if (range->block_count==0u ||
            range->start_lba>=device->total_blocks ||
            range->block_count>device->total_blocks-range->start_lba ||
            full_mount_regions_overlap(range->start_lba,range->block_count,
                journal_lba,journal_blocks))
            return NUS_FS_V2_FULL_MOUNT_INVALID;
        metadata_range =
            full_mount_region_contains(superblock.bitmap_start,superblock.bitmap_blocks,
                range->start_lba,range->block_count) ||
            full_mount_region_contains(superblock.inode_table_start,superblock.inode_table_blocks,
                range->start_lba,range->block_count) ||
            full_mount_region_contains(superblock.directory_table_start,superblock.directory_table_blocks,
                range->start_lba,range->block_count);
        if (!metadata_range) return NUS_FS_V2_FULL_MOUNT_INVALID;
        for (size_t j=0u;j<i;++j)
            if (full_mount_regions_overlap(range->start_lba,range->block_count,
                    allowed_ranges[j].start_lba,allowed_ranges[j].block_count))
                return NUS_FS_V2_FULL_MOUNT_INVALID;
    }
    if (nus_block_device_read(device,journal_lba,1u,journal_header_scratch,
            journal_header_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_V2_FULL_MOUNT_JOURNAL;
    if (memcmp(journal_header_scratch,batch_magic,8u)==0) {
        journal_result=nus_fs_journal_batch_recover_durable_scoped(
            durable,journal_lba,journal_blocks,allowed_ranges,
            allowed_range_count,journal_payload_scratch,
            journal_payload_capacity,journal_header_scratch,
            journal_header_capacity,&completed_sequence);
    } else if (memcmp(journal_header_scratch,v1_magic,8u)==0) {
        uint64_t target_lba=full_mount_le64(journal_header_scratch+24u);
        uint64_t target_blocks=full_mount_le64(journal_header_scratch+32u);
        if (target_blocks==0u ||
            !full_mount_range_contains(allowed_ranges,allowed_range_count,
                                       target_lba,target_blocks))
            return NUS_FS_V2_FULL_MOUNT_JOURNAL;
        journal_result=nus_fs_journal_recover_durable(
            durable,journal_lba,journal_blocks,journal_payload_scratch,
            journal_payload_capacity,&completed_sequence);
    } else {
        /* Empty journal is a valid clean state; unknown nonzero headers fail closed. */
        uint8_t any=0u;
        for (size_t i=0u;i<8u;++i) any|=journal_header_scratch[i];
        if (any!=0u) return NUS_FS_V2_FULL_MOUNT_JOURNAL;
        journal_result=NUS_FS_JOURNAL_OK;
    }
    if (journal_result!=NUS_FS_JOURNAL_OK)
        return NUS_FS_V2_FULL_MOUNT_JOURNAL;

    /* Existing v2 mount rereads LBA 0, then loads and validates bitmap+inodes.
       It writes only to the candidate inode table here. */
    completed_inodes=*inode_table;
    completed_inodes.slots=candidate_inode_slots;
    if (nus_fs_mount_v2(device,bitmap_buffer,bitmap_capacity,
            superblock_scratch,superblock_scratch_capacity,
            inode_scratch,inode_scratch_capacity,&completed_mount,
            &completed_inodes)!=NUS_FS_V2_MOUNT_OK)
        return NUS_FS_V2_FULL_MOUNT_METADATA;

    completed_directories=*directories;
    completed_directories.entries=candidate_directory_entries;
    if (nus_fs_directory_records_v2_load(device,
            superblock.directory_table_start,
            superblock.directory_table_blocks,&completed_inodes,
            &completed_directories,candidate_directory_entries,
            candidate_directory_capacity,directory_scratch,
            directory_scratch_capacity,&directory_blocks_read)!=NUS_FS_DIR_IO_OK)
        return NUS_FS_V2_FULL_MOUNT_DIRECTORY;

    memcpy(inode_table->slots,candidate_inode_slots,
           inode_table->capacity*sizeof(*candidate_inode_slots));
    inode_table->count=completed_inodes.count;
    memcpy(directories->entries,candidate_directory_entries,
           directories->capacity*sizeof(*candidate_directory_entries));
    directories->count=completed_directories.count;
    *mount_output=completed_mount;
    *replayed_sequence=completed_sequence;
    return NUS_FS_V2_FULL_MOUNT_OK;
}
