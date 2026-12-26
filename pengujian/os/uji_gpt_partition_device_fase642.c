#include "../../src/runtime/os/components/20-gpt-partition-device.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

#define DISK_BLOCKS 100u
#define BLOCK_SIZE 512u

typedef struct {
    uint8_t bytes[DISK_BLOCKS * BLOCK_SIZE];
    int fail_read;
    uint64_t fail_lba;
    unsigned reads;
    unsigned writes;
    unsigned flushes;
} mock_disk;

static void put32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void put64(uint8_t *p, uint64_t v) {
    put32(p, (uint32_t)v);
    put32(p + 4u, (uint32_t)(v >> 32));
}

static void make_header(uint8_t *sector, uint64_t current,
                        uint64_t backup, uint64_t entries_lba) {
    memset(sector, 0, BLOCK_SIZE);
    memcpy(sector, "EFI PART", 8u);
    put32(sector + 8u, 0x00010000u);
    put32(sector + 12u, 92u);
    put64(sector + 24u, current);
    put64(sector + 32u, backup);
    put64(sector + 40u, 34u);
    put64(sector + 48u, 90u);
    memset(sector + 56u, 0xA5, 16u);
    put64(sector + 72u, entries_lba);
    put32(sector + 80u, 4u);
    put32(sector + 84u, 128u);
    put32(sector + 88u, 0u);
    put32(sector + 16u, nus_gpt_crc32(sector, 92u));
}

static void refresh_header_crc(uint8_t *sector) {
    put32(sector + 16u, 0u);
    put32(sector + 16u, nus_gpt_crc32(sector, 92u));
}

static void make_protective_mbr(uint8_t *mbr) {
    memset(mbr, 0, BLOCK_SIZE);
    mbr[446u + 4u] = 0xEEu;
    put32(mbr + 446u + 8u, 1u);
    put32(mbr + 446u + 12u, 99u);
    mbr[510u] = 0x55u;
    mbr[511u] = 0xAAu;
}

static int disk_read(void *opaque, uint64_t lba, uint64_t count,
                     void *buffer) {
    mock_disk *disk = (mock_disk *)opaque;
    if (disk == NULL || buffer == NULL || count == 0u ||
        lba >= DISK_BLOCKS || count > DISK_BLOCKS - lba)
        return -1;
    if (disk->fail_read && lba <= disk->fail_lba &&
        disk->fail_lba < lba + count)
        return -1;
    memcpy(buffer, disk->bytes + (size_t)lba * BLOCK_SIZE,
           (size_t)count * BLOCK_SIZE);
    ++disk->reads;
    return 0;
}

static int disk_write(void *opaque, uint64_t lba, uint64_t count,
                      const void *buffer) {
    mock_disk *disk = (mock_disk *)opaque;
    if (disk == NULL || buffer == NULL || count == 0u ||
        lba >= DISK_BLOCKS || count > DISK_BLOCKS - lba)
        return -1;
    memcpy(disk->bytes + (size_t)lba * BLOCK_SIZE, buffer,
           (size_t)count * BLOCK_SIZE);
    ++disk->writes;
    return 0;
}

static int disk_flush(void *opaque) {
    mock_disk *disk = (mock_disk *)opaque;
    if (disk == NULL) return -1;
    ++disk->flushes;
    return 0;
}

static void initialize_gpt(mock_disk *disk) {
    static const uint8_t unique_guid[16] = {
        0x78u, 0x56u, 0x34u, 0x12u, 0xBCu, 0x9Au, 0xEFu, 0x4Du,
        0x81u, 0x23u, 0x45u, 0x67u, 0x89u, 0xABu, 0xCDu, 0xEFu
    };
    uint8_t *primary_entries;
    uint8_t *backup_entries;

    memset(disk, 0, sizeof(*disk));
    make_protective_mbr(disk->bytes);
    make_header(disk->bytes + BLOCK_SIZE, 1u, 99u, 2u);
    make_header(disk->bytes + 99u * BLOCK_SIZE, 99u, 1u, 98u);

    primary_entries = disk->bytes + 2u * BLOCK_SIZE;
    backup_entries = disk->bytes + 98u * BLOCK_SIZE;
    memset(primary_entries, 0, BLOCK_SIZE);
    primary_entries[0] = 0xA2u;
    memcpy(primary_entries + 16u, unique_guid, sizeof(unique_guid));
    put64(primary_entries + 32u, 34u);
    put64(primary_entries + 40u, 80u);
    memcpy(backup_entries, primary_entries, BLOCK_SIZE);

    put32(disk->bytes + BLOCK_SIZE + 88u,
          nus_gpt_crc32(primary_entries, BLOCK_SIZE));
    refresh_header_crc(disk->bytes + BLOCK_SIZE);
    put32(disk->bytes + 99u * BLOCK_SIZE + 88u,
          nus_gpt_crc32(backup_entries, BLOCK_SIZE));
    refresh_header_crc(disk->bytes + 99u * BLOCK_SIZE);
}

int main(void) {
    const char uuid[] = "12345678-9abc-4def-8123-456789abcdef";
    const char missing[] = "aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa";
    mock_disk disk;
    nus_block_device parent;
    nus_gpt_device_workspace workspace;
    nus_partition_block_device_context slice_context;
    nus_block_device slice;
    nus_gpt_partition_info partition;
    uint8_t sector[BLOCK_SIZE], primary_header[BLOCK_SIZE];
    uint8_t backup_header[BLOCK_SIZE], primary_entries[BLOCK_SIZE];
    uint8_t backup_entries[BLOCK_SIZE], write_buffer[BLOCK_SIZE];
    uint8_t read_buffer[BLOCK_SIZE];

    initialize_gpt(&disk);
    parent = (nus_block_device){
        &disk, DISK_BLOCKS, BLOCK_SIZE, disk_read, disk_write
    };
    workspace = (nus_gpt_device_workspace){
        sector, sizeof(sector),
        primary_header, sizeof(primary_header),
        backup_header, sizeof(backup_header),
        primary_entries, sizeof(primary_entries),
        backup_entries, sizeof(backup_entries)
    };
    memset(&slice_context, 0xA5, sizeof(slice_context));
    memset(&slice, 0x5A, sizeof(slice));
    memset(&partition, 0xC3, sizeof(partition));

    assert(nus_gpt_open_partition_by_partuuid(
        &parent, uuid, sizeof(uuid) - 1u, &workspace, &disk, disk_flush,
        &slice_context, &slice, &partition) == NUS_GPT_OK);
    assert(partition.first_lba == 34u);
    assert(partition.last_lba == 80u);
    assert(partition.block_count == 47u);
    assert(slice.total_blocks == 47u);
    assert(slice.block_size == BLOCK_SIZE);
    assert(slice.context == &slice_context);

    memset(write_buffer, 0x6Du, sizeof(write_buffer));
    memset(read_buffer, 0, sizeof(read_buffer));
    assert(nus_block_device_write(&slice, 46u, 1u, write_buffer,
                                 sizeof(write_buffer)) == NUS_BLOCK_IO_OK);
    assert(memcmp(disk.bytes + 80u * BLOCK_SIZE,
                  write_buffer, BLOCK_SIZE) == 0);
    assert(nus_block_device_read(&slice, 46u, 1u, read_buffer,
                                 sizeof(read_buffer)) == NUS_BLOCK_IO_OK);
    assert(memcmp(read_buffer, write_buffer, BLOCK_SIZE) == 0);
    assert(nus_block_device_read(&slice, 47u, 1u, read_buffer,
                                 sizeof(read_buffer)) == NUS_BLOCK_IO_RANGE);
    assert(nus_block_device_write(&slice, 46u, 2u, write_buffer,
                                  sizeof(write_buffer)) == NUS_BLOCK_IO_RANGE);
    assert(nus_partition_block_device_flush(&slice_context) == 0);
    assert(disk.writes == 1u && disk.flushes == 1u);

    /* A missing PARTUUID must not partially publish any output. */
    {
        nus_partition_block_device_context before_context = slice_context;
        nus_block_device before_slice = slice;
        nus_gpt_partition_info before_partition = partition;
        assert(nus_gpt_open_partition_by_partuuid(
            &parent, missing, sizeof(missing) - 1u, &workspace, &disk,
            disk_flush, &slice_context, &slice, &partition) ==
            NUS_GPT_PARTITION_NOT_FOUND);
        assert(memcmp(&slice_context, &before_context, sizeof(slice_context)) == 0);
        assert(memcmp(&slice, &before_slice, sizeof(slice)) == 0);
        assert(memcmp(&partition, &before_partition, sizeof(partition)) == 0);
    }

    /* A read failure also leaves the caller's outputs untouched. */
    {
        nus_partition_block_device_context before_context = slice_context;
        nus_block_device before_slice = slice;
        nus_gpt_partition_info before_partition = partition;
        disk.fail_read = 1;
        disk.fail_lba = 0u;
        assert(nus_gpt_open_partition_by_partuuid(
            &parent, uuid, sizeof(uuid) - 1u, &workspace, &disk,
            disk_flush, &slice_context, &slice, &partition) ==
            NUS_GPT_DEVICE_IO_FAILED);
        assert(memcmp(&slice_context, &before_context, sizeof(slice_context)) == 0);
        assert(memcmp(&slice, &before_slice, sizeof(slice)) == 0);
        assert(memcmp(&partition, &before_partition, sizeof(partition)) == 0);
        disk.fail_read = 0;
    }

    /* A GPT scratch buffer must not alias the PARTUUID input bytes. */
    {
        uint8_t *saved_scratch = workspace.sector_scratch;
        size_t saved_capacity = workspace.sector_scratch_capacity;
        workspace.sector_scratch = (uint8_t *)uuid;
        workspace.sector_scratch_capacity = sizeof(uuid) - 1u;
        assert(nus_gpt_open_partition_by_partuuid(
            &parent, uuid, sizeof(uuid) - 1u, &workspace, &disk,
            disk_flush, &slice_context, &slice, &partition) ==
            NUS_GPT_INVALID_ARGUMENT);
        workspace.sector_scratch = saved_scratch;
        workspace.sector_scratch_capacity = saved_capacity;
    }

    /* Output aliasing with a scratch buffer is rejected before any write. */
    {
        uint8_t *saved_scratch = workspace.sector_scratch;
        size_t saved_capacity = workspace.sector_scratch_capacity;
        workspace.sector_scratch = (uint8_t *)&slice;
        workspace.sector_scratch_capacity = sizeof(slice);
        assert(nus_gpt_open_partition_by_partuuid(
            &parent, uuid, sizeof(uuid) - 1u, &workspace, &disk,
            disk_flush, &slice_context, &slice, &partition) ==
            NUS_GPT_INVALID_ARGUMENT);
        workspace.sector_scratch = saved_scratch;
        workspace.sector_scratch_capacity = saved_capacity;
    }

    return 0;
}
