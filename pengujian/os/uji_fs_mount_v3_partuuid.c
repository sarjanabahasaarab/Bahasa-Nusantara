#include "20-fs-mount-v3-partuuid.h"
#include "09-multiboot2-root-mount.h"

/* Reuse the proven NUSFS v3 fixture and helpers without duplicating its
 * on-disk format construction. Rename its standalone main for this test TU. */
#define main nusfs_v3_existing_mount_contract_main
#include "uji_fs_mount_v3.c"
#undef main

#define PARENT_BLOCKS 8192u
#define PARTITION_START 64u

typedef struct {
    uint8_t bytes[PARENT_BLOCKS * BS];
    int fail_lba;
    unsigned flushes;
} parent_disk_t;

static parent_disk_t parent_disk;

static void put32le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

#ifndef NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN
static int parent_read(void *context, uint64_t lba, uint64_t count,
                       void *out) {
    parent_disk_t *disk = (parent_disk_t *)context;
    if (disk == 0 || out == 0 || count == 0u ||
        lba >= PARENT_BLOCKS || count > PARENT_BLOCKS - lba)
        return -1;
    if (disk->fail_lba >= 0 &&
        lba <= (uint64_t)disk->fail_lba &&
        (uint64_t)disk->fail_lba < lba + count)
        return -1;
    memcpy(out, disk->bytes + (size_t)lba * BS, (size_t)count * BS);
    return 0;
}

static int parent_write(void *context, uint64_t lba, uint64_t count,
                        const void *in) {
    parent_disk_t *disk = (parent_disk_t *)context;
    if (disk == 0 || in == 0 || count == 0u ||
        lba >= PARENT_BLOCKS || count > PARENT_BLOCKS - lba)
        return -1;
    memcpy(disk->bytes + (size_t)lba * BS, in, (size_t)count * BS);
    return 0;
}

static int parent_flush(void *context) {
    parent_disk_t *disk = (parent_disk_t *)context;
    if (disk == 0) return -1;
    ++disk->flushes;
    return 0;
}

#endif /* NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN */

static void make_parent_gpt(void) {
    static const uint8_t unique_guid[16] = {
        0x78u, 0x56u, 0x34u, 0x12u, 0xBCu, 0x9Au, 0xEFu, 0x4Du,
        0x81u, 0x23u, 0x45u, 0x67u, 0x89u, 0xABu, 0xCDu, 0xEFu
    };
    uint8_t *mbr = parent_disk.bytes;
    uint8_t *primary = parent_disk.bytes + BS;
    uint8_t *backup = parent_disk.bytes + (size_t)(PARENT_BLOCKS - 1u) * BS;
    uint8_t *primary_entries = parent_disk.bytes + (size_t)2u * BS;
    uint8_t *backup_entries = parent_disk.bytes +
        (size_t)(PARENT_BLOCKS - 2u) * BS;
    const uint64_t partition_last = PARTITION_START + NB - 1u;

    memset(mbr, 0, BS);
    mbr[446u + 4u] = 0xEEu;
    put32le(mbr + 446u + 8u, 1u);
    put32le(mbr + 446u + 12u, PARENT_BLOCKS - 1u);
    mbr[510u] = 0x55u;
    mbr[511u] = 0xAAu;

    memset(primary, 0, BS);
    memcpy(primary, "EFI PART", 8u);
    put32le(primary + 8u, 0x00010000u);
    put32le(primary + 12u, 92u);
    put64(primary + 24u, 1u);
    put64(primary + 32u, PARENT_BLOCKS - 1u);
    put64(primary + 40u, 34u);
    put64(primary + 48u, PARENT_BLOCKS - 34u);
    memset(primary + 56u, 0xA5, 16u);
    put64(primary + 72u, 2u);
    put32le(primary + 80u, 4u);
    put32le(primary + 84u, 128u);

    memset(backup, 0, BS);
    memcpy(backup, "EFI PART", 8u);
    put32le(backup + 8u, 0x00010000u);
    put32le(backup + 12u, 92u);
    put64(backup + 24u, PARENT_BLOCKS - 1u);
    put64(backup + 32u, 1u);
    put64(backup + 40u, 34u);
    put64(backup + 48u, PARENT_BLOCKS - 34u);
    memset(backup + 56u, 0xA5, 16u);
    put64(backup + 72u, PARENT_BLOCKS - 2u);
    put32le(backup + 80u, 4u);
    put32le(backup + 84u, 128u);

    memset(primary_entries, 0, BS);
    primary_entries[0] = 0xA2u;
    memcpy(primary_entries + 16u, unique_guid, sizeof unique_guid);
    put64(primary_entries + 32u, PARTITION_START);
    put64(primary_entries + 40u, partition_last);
    memcpy(backup_entries, primary_entries, BS);

    put32le(primary + 88u, nus_gpt_crc32(primary_entries, BS));
    put32le(primary + 16u, nus_gpt_crc32(primary, 92u));
    put32le(backup + 88u, nus_gpt_crc32(backup_entries, BS));
    put32le(backup + 16u, nus_gpt_crc32(backup, 92u));
}

#ifndef NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN
#ifndef NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN
int main(void) {
    const char uuid[] = "12345678-9abc-4def-8123-456789abcdef";
    const char missing_uuid[] = "aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa";
    static disk_t filesystem_disk;
    nus_fs_v3_format_layout layout;
    nus_block_device parent;
    nus_gpt_device_workspace gpt_workspace;
    uint8_t gpt_sector[BS], gpt_primary[BS], gpt_backup[BS];
    uint8_t gpt_primary_entries[BS], gpt_backup_entries[BS];
    nus_partition_block_device_context partition_context;
    nus_block_device partition_device;
    nus_gpt_partition_info partition;
    nus_fs_v3_mount mounted, before_mount;
    nus_fs_inode_v2_slot live_slots[16], candidate_slots[16], before_slots[16];
    nus_fs_inode_v2_table inodes = {live_slots, 16u, 0u};
    nus_fs_directory_entry live_entries[64], candidate_entries[64], before_entries[64];
    nus_fs_directory_table directories;
    uint8_t journal_payload[(JOURNAL_BLOCKS - 1u) * BS], journal_header[BS];
    uint8_t bitmap[NB / 8u], io[BS], inode_scratch[INODE_BLOCKS * BS];
    uint8_t directory_scratch[DIR_BLOCKS * BS], extent_map_scratch[BS];
    uint8_t extent_claim_bitmap[NB / 8u];
    nus_fs_data_extent extent_scratch[8];
    uint64_t sequence = 777u;
    nus_gpt_status partition_status = NUS_GPT_INVALID_ARGUMENT;
    nus_fs_v3_mount_result filesystem_status = NUS_FS_V3_MOUNT_INVALID;

    initialize_disk(&filesystem_disk, &layout);
    memset(&parent_disk, 0, sizeof(parent_disk));
    parent_disk.fail_lba = -1;
    memcpy(parent_disk.bytes + (size_t)PARTITION_START * BS,
           filesystem_disk.bytes, sizeof(filesystem_disk.bytes));
    make_parent_gpt();
    parent = (nus_block_device){
        &parent_disk, PARENT_BLOCKS, BS, parent_read, parent_write
    };
    gpt_workspace = (nus_gpt_device_workspace){
        gpt_sector, sizeof(gpt_sector),
        gpt_primary, sizeof(gpt_primary),
        gpt_backup, sizeof(gpt_backup),
        gpt_primary_entries, sizeof(gpt_primary_entries),
        gpt_backup_entries, sizeof(gpt_backup_entries)
    };

    memset(&mounted, 0xA5, sizeof(mounted));
    memset(live_slots, 0x5A, sizeof(live_slots));

    /*
     * A GPT output must never alias filesystem scratch. Otherwise partition
     * discovery could overwrite live input buffers before the mount routine
     * gets a chance to validate its own workspace aliases.
     */
    {
        union {
            nus_partition_block_device_context context;
            uint8_t bytes[(JOURNAL_BLOCKS - 1u) * BS];
        } alias_journal;
        memset(alias_journal.bytes, 0xC7, sizeof(alias_journal.bytes));
        assert(nus_fs_mount_v3_from_partuuid(
            &parent, uuid, sizeof(uuid) - 1u, &gpt_workspace,
            &parent_disk, parent_flush,
            &alias_journal.context, &partition_device, &partition,
            alias_journal.bytes, sizeof(alias_journal.bytes),
            journal_header, sizeof(journal_header),
            bitmap, sizeof(bitmap), io, sizeof(io),
            inode_scratch, sizeof(inode_scratch),
            directory_scratch, sizeof(directory_scratch),
            extent_map_scratch, sizeof(extent_map_scratch),
            extent_scratch, 8u, extent_claim_bitmap, sizeof(extent_claim_bitmap),
            &mounted, &inodes, candidate_slots, 16u,
            &directories, candidate_entries, 64u, &sequence,
            &partition_status, &filesystem_status) ==
            NUS_FS_V3_PARTUUID_MOUNT_INVALID);
        for (size_t i = 0u; i < sizeof(alias_journal.bytes); ++i)
            assert(alias_journal.bytes[i] == 0xC7u);
    }
    assert(nus_fs_directory_table_init(&directories, live_entries, 64u) ==
           NUS_FS_DIR_OK);
    assert(nus_fs_directory_insert(&directories, 77u, 88u, "sentinel", 8u) ==
           NUS_FS_DIR_OK);

    {
        static const char command_line[] =
            "console=ttyS0 root=PARTUUID=12345678-9abc-4def-8123-456789abcdef";
        uint8_t mbi[128];
        size_t command_size = 8u + sizeof(command_line);
        size_t command_aligned = (command_size + 7u) & ~(size_t)7u;
        size_t total = 8u + command_aligned + 8u;
        nus_mb2_root_mount_workspace root_workspace = {
            .parent_device = &parent, .gpt_workspace = &gpt_workspace,
            .parent_flush_context = &parent_disk, .parent_flush = parent_flush,
            .partition_context = &partition_context,
            .partition_device = &partition_device, .partition = &partition,
            .journal_payload_scratch = journal_payload,
            .journal_payload_capacity = sizeof(journal_payload),
            .journal_header_scratch = journal_header,
            .journal_header_capacity = sizeof(journal_header),
            .bitmap_buffer = bitmap, .bitmap_capacity = sizeof(bitmap),
            .io_scratch = io, .io_scratch_capacity = sizeof(io),
            .inode_scratch = inode_scratch,
            .inode_scratch_capacity = sizeof(inode_scratch),
            .directory_scratch = directory_scratch,
            .directory_scratch_capacity = sizeof(directory_scratch),
            .extent_map_scratch = extent_map_scratch,
            .extent_map_scratch_capacity = sizeof(extent_map_scratch),
            .extent_scratch = extent_scratch, .extent_capacity = 8u,
            .extent_claim_bitmap = extent_claim_bitmap,
            .extent_claim_bitmap_capacity = sizeof(extent_claim_bitmap),
            .mount = &mounted, .inode_table = &inodes,
            .candidate_inode_slots = candidate_slots,
            .candidate_inode_capacity = 16u,
            .directories = &directories,
            .candidate_directory_entries = candidate_entries,
            .candidate_directory_capacity = 64u,
            .replayed_sequence = &sequence,
            .partition_status = &partition_status,
            .filesystem_status = &filesystem_status
        };
        memset(mbi, 0, sizeof(mbi));
        put32le(mbi, (uint32_t)total);
        put32le(mbi + 4u, 0u);
        put32le(mbi + 8u, 1u);
        put32le(mbi + 12u, (uint32_t)command_size);
        memcpy(mbi + 16u, command_line, sizeof(command_line));
        put32le(mbi + 8u + command_aligned, 0u);
        put32le(mbi + 12u + command_aligned, 8u);
        assert(nus_mb2_mount_root_filesystem(mbi, total, &root_workspace) ==
               NUS_MB2_ROOT_MOUNT_OK);

        /* Missing root= must not disturb the already-published live mount. */
        {
            static const char no_root_command[] = "console=ttyS0";
            uint8_t no_root_mbi[64];
            size_t no_root_tag_size = 8u + sizeof(no_root_command);
            size_t no_root_aligned = (no_root_tag_size + 7u) & ~(size_t)7u;
            size_t no_root_total = 8u + no_root_aligned + 8u;
            nus_fs_v3_mount published_mount = mounted;
            nus_block_device published_partition = partition_device;
            memset(no_root_mbi, 0, sizeof(no_root_mbi));
            put32le(no_root_mbi, (uint32_t)no_root_total);
            put32le(no_root_mbi + 4u, 0u);
            put32le(no_root_mbi + 8u, 1u);
            put32le(no_root_mbi + 12u, (uint32_t)no_root_tag_size);
            memcpy(no_root_mbi + 16u, no_root_command, sizeof(no_root_command));
            put32le(no_root_mbi + 8u + no_root_aligned, 0u);
            put32le(no_root_mbi + 12u + no_root_aligned, 8u);
            assert(nus_mb2_mount_root_filesystem(
                no_root_mbi, no_root_total, &root_workspace) ==
                NUS_MB2_ROOT_MOUNT_NO_ROOT);
            assert(memcmp(&mounted, &published_mount, sizeof(mounted)) == 0);
            assert(memcmp(&partition_device, &published_partition,
                          sizeof(partition_device)) == 0);
        }
    }

    assert(partition_status == NUS_GPT_OK);
    assert(filesystem_status == NUS_FS_V3_MOUNT_OK);
    assert(partition.first_lba == PARTITION_START);
    assert(partition.block_count == NB);
    assert(partition_device.total_blocks == NB);
    assert(partition_device.context == &partition_context);
    assert(mounted.mounted == 1);
    assert(mounted.layout.total_blocks == NB);
    assert(inodes.count == 2u);
    assert(directories.count == 1u);
    assert(nus_fs_directory_find(&directories, 1u, "file.txt", 8u) != 0);

    /* LBA 0 on the returned slice is the partition's superblock, not the
     * parent's protective MBR. */
    memset(io, 0, sizeof(io));
    assert(nus_block_device_read(&partition_device, 0u, 1u, io, sizeof(io)) ==
           NUS_BLOCK_IO_OK);
    assert(memcmp(io, parent_disk.bytes + (size_t)PARTITION_START * BS, BS) == 0);

    /* Invalid PARTUUID must not replace the live mount, namespace or slice. */
    before_mount = mounted;
    memcpy(before_slots, live_slots, sizeof(live_slots));
    memcpy(before_entries, live_entries, sizeof(live_entries));
    {
        nus_partition_block_device_context before_context = partition_context;
        nus_block_device before_device = partition_device;
        nus_gpt_partition_info before_partition = partition;
        sequence = 123u;
        assert(nus_fs_mount_v3_from_partuuid(
            &parent, missing_uuid, sizeof(missing_uuid) - 1u, &gpt_workspace,
            &parent_disk, parent_flush,
            &partition_context, &partition_device, &partition,
            journal_payload, sizeof(journal_payload),
            journal_header, sizeof(journal_header),
            bitmap, sizeof(bitmap), io, sizeof(io),
            inode_scratch, sizeof(inode_scratch),
            directory_scratch, sizeof(directory_scratch),
            extent_map_scratch, sizeof(extent_map_scratch),
            extent_scratch, 8u, extent_claim_bitmap, sizeof(extent_claim_bitmap),
            &mounted, &inodes, candidate_slots, 16u,
            &directories, candidate_entries, 64u, &sequence,
            &partition_status, &filesystem_status) ==
            NUS_FS_V3_PARTUUID_MOUNT_PARTITION_DISCOVERY);
        assert(partition_status == NUS_GPT_PARTITION_NOT_FOUND);
        assert(memcmp(&partition_context, &before_context, sizeof(before_context)) == 0);
        assert(memcmp(&partition_device, &before_device, sizeof(before_device)) == 0);
        assert(memcmp(&partition, &before_partition, sizeof(before_partition)) == 0);
        assert(memcmp(&mounted, &before_mount, sizeof(mounted)) == 0);
        assert(memcmp(live_slots, before_slots, sizeof(live_slots)) == 0);
        assert(memcmp(live_entries, before_entries, sizeof(live_entries)) == 0);
        assert(sequence == 123u);
    }

    /* GPT read failure must stop before filesystem mount and preserve outputs. */
    {
        nus_partition_block_device_context before_context = partition_context;
        nus_block_device before_device = partition_device;
        nus_gpt_partition_info before_partition = partition;
        parent_disk.fail_lba = 0;
        assert(nus_fs_mount_v3_from_partuuid(
            &parent, uuid, sizeof(uuid) - 1u, &gpt_workspace,
            &parent_disk, parent_flush,
            &partition_context, &partition_device, &partition,
            journal_payload, sizeof(journal_payload),
            journal_header, sizeof(journal_header),
            bitmap, sizeof(bitmap), io, sizeof(io),
            inode_scratch, sizeof(inode_scratch),
            directory_scratch, sizeof(directory_scratch),
            extent_map_scratch, sizeof(extent_map_scratch),
            extent_scratch, 8u, extent_claim_bitmap, sizeof(extent_claim_bitmap),
            &mounted, &inodes, candidate_slots, 16u,
            &directories, candidate_entries, 64u, &sequence,
            &partition_status, &filesystem_status) ==
            NUS_FS_V3_PARTUUID_MOUNT_PARTITION_DISCOVERY);
        assert(partition_status == NUS_GPT_DEVICE_IO_FAILED);
        assert(memcmp(&partition_context, &before_context, sizeof(before_context)) == 0);
        assert(memcmp(&partition_device, &before_device, sizeof(before_device)) == 0);
        assert(memcmp(&partition, &before_partition, sizeof(before_partition)) == 0);
        assert(memcmp(&mounted, &before_mount, sizeof(mounted)) == 0);
        parent_disk.fail_lba = -1;
    }

    return 0;
}

#endif /* NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN */

#endif /* NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN */
