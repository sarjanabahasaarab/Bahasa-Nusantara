#include "../../src/runtime/os/components/19-gpt-reader.h"
#include "../../src/runtime/os/components/20-gpt-partition-device.h"

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void put64(uint8_t *p, uint64_t v) { put32(p,(uint32_t)v); put32(p+4u,(uint32_t)(v>>32)); }

static void make_header(uint8_t *s, size_t sector_size,
                        uint64_t current, uint64_t backup, uint64_t entries_lba) {
    memset(s,0,sector_size);
    memcpy(s,"EFI PART",8u);
    put32(s+8u,0x00010000u); put32(s+12u,92u);
    put64(s+24u,current); put64(s+32u,backup);
    put64(s+40u,34u); put64(s+48u,90u);
    memset(s+56u,0xA5,16u);
    put64(s+72u,entries_lba); put32(s+80u,4u); put32(s+84u,128u);
    put32(s+88u,0u);
    put32(s+16u,nus_gpt_crc32(s,92u));
}
static void refresh_header_crc(uint8_t *s) {
    put32(s+16u,0u);
    put32(s+16u,nus_gpt_crc32(s,92u));
}
static void make_entry(uint8_t *e, uint64_t first, uint64_t last, uint8_t id) {
    memset(e,0,128u); e[0]=0xA2u; e[16]=id; put64(e+32u,first); put64(e+40u,last);
}

typedef struct { uint8_t bytes[100u*512u]; int fail_read; uint64_t fail_lba; uint64_t writes; } mock_gpt_disk;
static int mock_gpt_read(void *opaque,uint64_t lba,uint64_t count,void *buffer) {
    mock_gpt_disk *disk=(mock_gpt_disk*)opaque;
    if(!disk||!buffer||count==0u||lba>=100u||count>100u-lba)return -1;
    if(disk->fail_read&&lba<=disk->fail_lba&&disk->fail_lba<lba+count)return -1;
    memcpy(buffer,disk->bytes+(size_t)lba*512u,(size_t)count*512u);
    return 0;
}
static int mock_gpt_write(void *opaque,uint64_t lba,uint64_t count,const void *buffer) {
    mock_gpt_disk *disk=(mock_gpt_disk*)opaque;
    if(!disk||!buffer||count==0u||lba>=100u||count>100u-lba)return -1;
    memcpy(disk->bytes+(size_t)lba*512u,buffer,(size_t)count*512u);
    ++disk->writes;return 0;
}
static int mock_gpt_flush(void *opaque) { return opaque ? 0 : -1; }
static void make_protective_mbr(uint8_t *mbr) {
    memset(mbr,0,512u);
    mbr[446u+4u]=0xEEu;
    put32(mbr+446u+8u,1u);
    put32(mbr+446u+12u,99u);
    mbr[510u]=0x55u;mbr[511u]=0xAAu;
}

int main(void) {
    uint8_t primary[512], backup[512], entries[512], backup_entries[512];
    nus_gpt_header_info h;
    uint32_t active=77u;

    make_header(primary,sizeof primary,1u,99u,2u);
    assert(nus_gpt_header_validate(primary,sizeof primary,1u,100u,&h)==NUS_GPT_OK);
    make_entry(entries,34u,40u,1u);
    make_entry(entries+128u,41u,50u,2u);
    memset(entries+256u,0,256u);
    h.entries_crc32=nus_gpt_crc32(entries,sizeof entries);
    assert(nus_gpt_entries_validate(entries,sizeof entries,&h,&active)==NUS_GPT_OK);
    assert(active==2u);
    assert(nus_gpt_entries_validate(entries,511u,&h,&active)==NUS_GPT_TRUNCATED_ENTRIES);
    entries[0]^=1u;
    assert(nus_gpt_entries_validate(entries,sizeof entries,&h,&active)==NUS_GPT_BAD_ENTRY_CRC);
    entries[0]^=1u;
    h.entries_crc32=nus_gpt_crc32(entries,sizeof entries);
    put64(entries+128u+32u,40u);
    h.entries_crc32=nus_gpt_crc32(entries,sizeof entries);
    assert(nus_gpt_entries_validate(entries,sizeof entries,&h,&active)==NUS_GPT_PARTITION_OVERLAP);

    make_header(primary,sizeof primary,1u,99u,2u);
    put64(primary+72u,34u); refresh_header_crc(primary);
    assert(nus_gpt_header_validate(primary,sizeof primary,1u,100u,&h)==NUS_GPT_BAD_GEOMETRY);
    make_header(primary,sizeof primary,1u,99u,2u);
    primary[16]^=1u;
    assert(nus_gpt_header_validate(primary,sizeof primary,1u,100u,&h)==NUS_GPT_BAD_HEADER_CRC);
    assert(nus_gpt_header_validate(NULL,sizeof primary,1u,100u,&h)==NUS_GPT_INVALID_ARGUMENT);

    /* Both copies must be reciprocal, use the same disk GUID and match arrays. */
    make_header(primary,sizeof primary,1u,99u,2u);
    make_header(backup,sizeof backup,99u,1u,98u);
    make_entry(entries,34u,40u,1u);
    make_entry(entries+128u,41u,50u,2u);
    memset(entries+256u,0,256u);
    memcpy(backup_entries,entries,sizeof entries);
    put32(primary+88u,nus_gpt_crc32(entries,sizeof entries));
    refresh_header_crc(primary);
    put32(backup+88u,nus_gpt_crc32(backup_entries,sizeof backup_entries));
    refresh_header_crc(backup);
    assert(nus_gpt_pair_validate(primary,backup,sizeof primary,100u,
        entries,backup_entries,sizeof entries,&active)==NUS_GPT_OK);
    assert(active==2u);

    /* PARTUUID text uses canonical UUID byte order; GPT stores its first
       three fields little-endian in the unique partition GUID. */
    {
        static const uint8_t raw_guid[16] = {
            0x78u,0x56u,0x34u,0x12u,0xBCu,0x9Au,0xEFu,0x4Du,
            0x81u,0x23u,0x45u,0x67u,0x89u,0xABu,0xCDu,0xEFu
        };
        const char uuid[] = "12345678-9abc-4def-8123-456789abcdef";
        nus_gpt_partition_info partition;
        nus_gpt_partition_info before;
        memcpy(entries + 16u, raw_guid, sizeof raw_guid);
        memcpy(backup_entries + 16u, raw_guid, sizeof raw_guid);
        put32(primary+88u,nus_gpt_crc32(entries,sizeof entries)); refresh_header_crc(primary);
        put32(backup+88u,nus_gpt_crc32(backup_entries,sizeof backup_entries)); refresh_header_crc(backup);
        assert(nus_gpt_find_partition_by_partuuid(primary,backup,sizeof primary,100u,
            entries,backup_entries,sizeof entries,uuid,sizeof uuid-1u,&partition)==NUS_GPT_OK);
        assert(partition.first_lba==34u&&partition.last_lba==40u&&partition.block_count==7u);
        assert(memcmp(partition.unique_guid,raw_guid,sizeof raw_guid)==0);
        memset(&before,0xA5,sizeof before);partition=before;
        assert(nus_gpt_find_partition_by_partuuid(primary,backup,sizeof primary,100u,
            entries,backup_entries,sizeof entries,uuid,35u,&partition)==NUS_GPT_INVALID_ARGUMENT);
        assert(memcmp(&partition,&before,sizeof before)==0);
        assert(nus_gpt_find_partition_by_partuuid(primary,backup,sizeof primary,100u,
            entries,backup_entries,sizeof entries,"aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa",36u,&partition)==NUS_GPT_PARTITION_NOT_FOUND);
    }

    backup[56u]^=1u; refresh_header_crc(backup);
    assert(nus_gpt_pair_validate(primary,backup,sizeof primary,100u,
        entries,backup_entries,sizeof entries,&active)==NUS_GPT_HEADER_MISMATCH);
    backup[56u]^=1u; refresh_header_crc(backup);

    put64(backup+32u,2u); refresh_header_crc(backup);
    assert(nus_gpt_pair_validate(primary,backup,sizeof primary,100u,
        entries,backup_entries,sizeof entries,&active)==NUS_GPT_BAD_GEOMETRY);
    put64(backup+32u,1u); refresh_header_crc(backup);

    backup_entries[0]^=1u;
    assert(nus_gpt_pair_validate(primary,backup,sizeof primary,100u,
        entries,backup_entries,sizeof entries,&active)==NUS_GPT_BAD_ENTRY_CRC);
    backup_entries[0]^=1u;
    backup_entries[127]^=1u;
    /* Recompute backup table CRC in its header: a divergent but CRC-valid copy
       must still be rejected as inconsistent with the primary table. */
    put32(backup+88u,nus_gpt_crc32(backup_entries,sizeof backup_entries));
    refresh_header_crc(backup);
    put32(primary+88u,nus_gpt_crc32(entries,sizeof entries));
    refresh_header_crc(primary);
    assert(nus_gpt_pair_validate(primary,backup,sizeof primary,100u,
        entries,backup_entries,sizeof entries,&active)==NUS_GPT_HEADER_MISMATCH);

    /* Read the protective MBR and both GPT copies through the block-device API. */
    {
        mock_gpt_disk disk;
        nus_block_device device={&disk,100u,512u,mock_gpt_read,mock_gpt_write};
        uint8_t sector[512],primary_header[512],backup_header[512];
        uint8_t primary_entries[512],backup_entries[512];
        nus_gpt_device_workspace workspace={
            sector,sizeof sector,primary_header,sizeof primary_header,
            backup_header,sizeof backup_header,primary_entries,sizeof primary_entries,
            backup_entries,sizeof backup_entries
        };
        nus_gpt_partition_info partition,before;
        const char uuid[]="12345678-9abc-4def-8123-456789abcdef";
        const uint8_t raw_guid[16]={
            0x78u,0x56u,0x34u,0x12u,0xBCu,0x9Au,0xEFu,0x4Du,
            0x81u,0x23u,0x45u,0x67u,0x89u,0xABu,0xCDu,0xEFu
        };
        memset(&disk,0,sizeof disk);
        make_protective_mbr(disk.bytes);
        make_header(disk.bytes+512u,512u,1u,99u,2u);
        make_header(disk.bytes+99u*512u,512u,99u,1u,98u);
        make_entry(disk.bytes+2u*512u,34u,80u,1u);
        memcpy(disk.bytes+2u*512u+16u,raw_guid,sizeof raw_guid);
        memcpy(disk.bytes+98u*512u,disk.bytes+2u*512u,512u);
        put32(disk.bytes+512u+88u,nus_gpt_crc32(disk.bytes+2u*512u,512u));
        refresh_header_crc(disk.bytes+512u);
        put32(disk.bytes+99u*512u+88u,nus_gpt_crc32(disk.bytes+98u*512u,512u));
        refresh_header_crc(disk.bytes+99u*512u);
        assert(nus_gpt_device_find_partition_by_partuuid(&device,uuid,sizeof uuid-1u,
            &workspace,&partition)==NUS_GPT_OK);
        assert(partition.first_lba==34u&&partition.last_lba==80u&&partition.block_count==47u);
        {
            nus_partition_block_device_context slice_context;
            nus_block_device slice;
            nus_gpt_partition_info opened;
            uint8_t probe[512],replacement[512];
            memset(probe,0,sizeof probe);memset(replacement,0x5Au,sizeof replacement);
            assert(nus_gpt_open_partition_by_partuuid(&device,uuid,sizeof uuid-1u,
                &workspace,&disk,mock_gpt_flush,&slice_context,&slice,&opened)==NUS_GPT_OK);
            assert(slice.total_blocks==47u&&slice.block_size==512u);
            assert(opened.first_lba==34u&&opened.block_count==47u);
            assert(nus_block_device_read(&slice,0u,1u,probe,sizeof probe)==NUS_BLOCK_IO_OK);
            assert(memcmp(probe,disk.bytes+34u*512u,sizeof probe)==0);
            assert(nus_block_device_write(&slice,46u,1u,replacement,sizeof replacement)==NUS_BLOCK_IO_OK);
            assert(memcmp(disk.bytes+80u*512u,replacement,sizeof replacement)==0);
            assert(nus_block_device_write(&slice,47u,1u,replacement,sizeof replacement)==NUS_BLOCK_IO_RANGE);
            assert(nus_block_device_read(&slice,47u,1u,probe,sizeof probe)==NUS_BLOCK_IO_RANGE);
            assert(nus_partition_block_device_flush(&slice_context)==0);
            assert(nus_gpt_open_partition_by_partuuid(&device,uuid,sizeof uuid-1u,
                &workspace,&disk,NULL,&slice_context,&slice,&opened)==NUS_GPT_INVALID_ARGUMENT);
        }
        memset(&before,0xA5,sizeof before);partition=before;
        disk.bytes[510u]=0u;
        assert(nus_gpt_device_find_partition_by_partuuid(&device,uuid,sizeof uuid-1u,
            &workspace,&partition)==NUS_GPT_PROTECTIVE_MBR_INVALID);
        assert(memcmp(&partition,&before,sizeof before)==0);
        disk.bytes[510u]=0x55u;disk.fail_read=1;disk.fail_lba=0u;
        assert(nus_gpt_device_find_partition_by_partuuid(&device,uuid,sizeof uuid-1u,
            &workspace,&partition)==NUS_GPT_DEVICE_IO_FAILED);
        disk.fail_read=0;
        workspace.primary_entries_capacity=511u;
        assert(nus_gpt_device_find_partition_by_partuuid(&device,uuid,sizeof uuid-1u,
            &workspace,&partition)==NUS_GPT_WORKSPACE_TOO_SMALL);
    }

    puts("[LULUS] GPT reader native: CRC, primary/backup reciprocity, disk GUID, identical arrays, geometry, bounds, overlap.");
    return 0;
}
