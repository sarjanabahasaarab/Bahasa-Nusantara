#include "09-filesystem-journal.h"
#include <string.h>

#define NUS_JOURNAL_HEADER_BYTES 64u
#define NUS_JOURNAL_STATE_COMMITTED 2u

static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void put64(uint8_t *p, uint64_t v) {
    for (unsigned i=0u;i<8u;++i) p[i]=(uint8_t)(v>>(i*8u));
}
static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) | ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static uint64_t get64(const uint8_t *p) {
    uint64_t v=0u; for (unsigned i=0u;i<8u;++i) v|=(uint64_t)p[i]<<(i*8u); return v;
}
static uint32_t crc32(const uint8_t *data, size_t length) {
    uint32_t crc=0xffffffffu;
    for (size_t i=0u;i<length;++i) {
        crc^=data[i];
        for (unsigned bit=0u;bit<8u;++bit)
            crc=(crc>>1) ^ (0xedb88320u & (uint32_t)-(int32_t)(crc&1u));
    }
    return ~crc;
}
static int overlaps(uint64_t a, uint64_t an, uint64_t b, uint64_t bn) {
    return a < b + bn && b < a + an;
}
static nus_fs_journal_result validate_layout(
    const nus_block_device *d, uint64_t jlba, uint64_t jblocks,
    uint64_t target, uint64_t count, size_t *bytes) {
    uint64_t n;
    if (!d || !d->block_size || !d->total_blocks || !d->read_blocks ||
        !d->write_blocks || jblocks < 2u || jlba >= d->total_blocks ||
        jblocks > d->total_blocks-jlba || count == 0u || count >= jblocks ||
        target >= d->total_blocks || count > d->total_blocks-target)
        return NUS_FS_JOURNAL_INVALID;
    if (overlaps(jlba,jblocks,target,count)) return NUS_FS_JOURNAL_RANGE;
    if ((uint64_t)d->block_size < NUS_JOURNAL_HEADER_BYTES ||
        count > (uint64_t)(SIZE_MAX/(size_t)d->block_size))
        return NUS_FS_JOURNAL_BUFFER_SMALL;
    n=count*(uint64_t)d->block_size;
    if (n>(uint64_t)SIZE_MAX) return NUS_FS_JOURNAL_BUFFER_SMALL;
    *bytes=(size_t)n;
    return NUS_FS_JOURNAL_OK;
}
static void encode_header(uint8_t *b, size_t block_size, uint64_t target,
                          uint64_t count, uint64_t sequence, uint32_t payload_crc) {
    memset(b,0,block_size);
    memcpy(b,"NUSJNL01",8u);
    put32(b+8u,1u); put32(b+12u,NUS_JOURNAL_STATE_COMMITTED);
    put64(b+16u,sequence); put64(b+24u,target); put64(b+32u,count);
    put32(b+40u,payload_crc); put32(b+44u,0u);
    put32(b+44u,crc32(b,NUS_JOURNAL_HEADER_BYTES));
}
static void clear_header(uint8_t *b, size_t block_size) {
    memset(b,0,block_size);
}
static nus_fs_journal_result read_committed_payload(
    const nus_block_device *d, uint64_t jlba, uint64_t jblocks,
    uint8_t *scratch, size_t scratch_capacity,
    uint64_t *target, uint64_t *count, uint64_t *sequence, size_t *bytes) {
    uint32_t expected,actual;
    nus_fs_journal_result v;
    if (nus_block_device_read(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    if (memcmp(scratch,"NUSJNL01",8u)!=0) {
        *sequence=0u;
        return NUS_FS_JOURNAL_OK;
    }
    if (get32(scratch+8u)!=1u || get32(scratch+12u)!=NUS_JOURNAL_STATE_COMMITTED)
        return NUS_FS_JOURNAL_CORRUPT;
    {
        uint8_t saved[4]; uint32_t stored=get32(scratch+44u);
        memcpy(saved,scratch+44u,4u); put32(scratch+44u,0u);
        actual=crc32(scratch,NUS_JOURNAL_HEADER_BYTES);
        memcpy(scratch+44u,saved,4u);
        if (stored!=actual) return NUS_FS_JOURNAL_CORRUPT;
    }
    *sequence=get64(scratch+16u); *target=get64(scratch+24u);
    *count=get64(scratch+32u); expected=get32(scratch+40u);
    if (*sequence==0u) return NUS_FS_JOURNAL_CORRUPT;
    v=validate_layout(d,jlba,jblocks,*target,*count,bytes);
    if (v!=NUS_FS_JOURNAL_OK) return NUS_FS_JOURNAL_CORRUPT;
    if (scratch_capacity<*bytes) return NUS_FS_JOURNAL_BUFFER_SMALL;
    if (nus_block_device_read(d,jlba+1u,*count,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    if (crc32(scratch,*bytes)!=expected) return NUS_FS_JOURNAL_CORRUPT;
    return NUS_FS_JOURNAL_OK;
}
nus_fs_journal_result nus_fs_journal_commit(
    const nus_block_device *d, uint64_t jlba, uint64_t jblocks,
    uint64_t target, uint64_t count, const uint8_t *payload,
    size_t payload_capacity, uint64_t sequence,
    uint8_t *scratch, size_t scratch_capacity) {
    size_t bytes=0u;
    nus_fs_journal_result v;
    if (!payload || !scratch || sequence==0u) return NUS_FS_JOURNAL_INVALID;
    v=validate_layout(d,jlba,jblocks,target,count,&bytes);
    if (v!=NUS_FS_JOURNAL_OK) return v;
    if (payload_capacity<bytes || scratch_capacity<(size_t)d->block_size)
        return NUS_FS_JOURNAL_BUFFER_SMALL;
    if (nus_block_device_read(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    if (memcmp(scratch,"NUSJNL01",8u)==0 &&
        get32(scratch+12u)==NUS_JOURNAL_STATE_COMMITTED)
        return NUS_FS_JOURNAL_SEQUENCE;
    if (nus_block_device_write(d,jlba+1u,count,payload,bytes)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    encode_header(scratch,(size_t)d->block_size,target,count,sequence,crc32(payload,bytes));
    if (nus_block_device_write(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    if (nus_block_device_write(d,target,count,payload,bytes)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    clear_header(scratch,(size_t)d->block_size);
    if (nus_block_device_write(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    return NUS_FS_JOURNAL_OK;
}
nus_fs_journal_result nus_fs_journal_recover(
    const nus_block_device *d, uint64_t jlba, uint64_t jblocks,
    uint8_t *scratch, size_t scratch_capacity, uint64_t *replayed_sequence) {
    uint64_t target=0u,count=0u,sequence=0u;
    size_t bytes=0u;
    nus_fs_journal_result v;
    if (!d || !scratch || !replayed_sequence || !d->block_size ||
        scratch_capacity<(size_t)d->block_size || jblocks<2u ||
        jlba>=d->total_blocks || jblocks>d->total_blocks-jlba ||
        d->block_size<NUS_JOURNAL_HEADER_BYTES)
        return NUS_FS_JOURNAL_INVALID;
    *replayed_sequence=0u;
    v=read_committed_payload(d,jlba,jblocks,scratch,scratch_capacity,
        &target,&count,&sequence,&bytes);
    if (v!=NUS_FS_JOURNAL_OK) return v;
    if (sequence==0u) return NUS_FS_JOURNAL_OK;
    if (nus_block_device_write(d,target,count,scratch,bytes)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    memset(scratch,0,(size_t)d->block_size);
    if (nus_block_device_write(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    *replayed_sequence=sequence;
    return NUS_FS_JOURNAL_OK;
}
static int durable_flush(const nus_fs_journal_durable_device *durable) {
    return durable->flush(durable->flush_context)==0;
}
nus_fs_journal_result nus_fs_journal_commit_durable(
    const nus_fs_journal_durable_device *durable, uint64_t jlba,
    uint64_t jblocks, uint64_t target, uint64_t count,
    const uint8_t *payload, size_t payload_capacity, uint64_t sequence,
    uint8_t *scratch, size_t scratch_capacity) {
    const nus_block_device *d;
    size_t bytes=0u;
    nus_fs_journal_result v;
    if (!durable || !durable->device || !durable->flush ||
        !payload || !scratch || sequence==0u)
        return NUS_FS_JOURNAL_INVALID;
    d=durable->device;
    v=validate_layout(d,jlba,jblocks,target,count,&bytes);
    if (v!=NUS_FS_JOURNAL_OK) return v;
    if (payload_capacity<bytes || scratch_capacity<(size_t)d->block_size)
        return NUS_FS_JOURNAL_BUFFER_SMALL;
    if (nus_block_device_read(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    if (memcmp(scratch,"NUSJNL01",8u)==0 &&
        get32(scratch+12u)==NUS_JOURNAL_STATE_COMMITTED)
        return NUS_FS_JOURNAL_SEQUENCE;
    if (nus_block_device_write(d,jlba+1u,count,payload,bytes)!=NUS_BLOCK_IO_OK ||
        !durable_flush(durable))
        return NUS_FS_JOURNAL_DEVICE;
    encode_header(scratch,(size_t)d->block_size,target,count,sequence,crc32(payload,bytes));
    if (nus_block_device_write(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK ||
        !durable_flush(durable))
        return NUS_FS_JOURNAL_DEVICE;
    if (nus_block_device_write(d,target,count,payload,bytes)!=NUS_BLOCK_IO_OK ||
        !durable_flush(durable))
        return NUS_FS_JOURNAL_DEVICE;
    clear_header(scratch,(size_t)d->block_size);
    if (nus_block_device_write(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK ||
        !durable_flush(durable))
        return NUS_FS_JOURNAL_DEVICE;
    return NUS_FS_JOURNAL_OK;
}
nus_fs_journal_result nus_fs_journal_recover_durable(
    const nus_fs_journal_durable_device *durable, uint64_t jlba,
    uint64_t jblocks, uint8_t *scratch, size_t scratch_capacity,
    uint64_t *replayed_sequence) {
    const nus_block_device *d;
    uint64_t target=0u,count=0u,sequence=0u;
    size_t bytes=0u;
    nus_fs_journal_result v;
    if (!durable || !durable->device || !durable->flush || !scratch ||
        !replayed_sequence)
        return NUS_FS_JOURNAL_INVALID;
    d=durable->device;
    if (!d->block_size || scratch_capacity<(size_t)d->block_size ||
        jblocks<2u || jlba>=d->total_blocks ||
        jblocks>d->total_blocks-jlba ||
        d->block_size<NUS_JOURNAL_HEADER_BYTES)
        return NUS_FS_JOURNAL_INVALID;
    *replayed_sequence=0u;
    v=read_committed_payload(d,jlba,jblocks,scratch,scratch_capacity,
        &target,&count,&sequence,&bytes);
    if (v!=NUS_FS_JOURNAL_OK) return v;
    if (sequence==0u) return NUS_FS_JOURNAL_OK;
    if (nus_block_device_write(d,target,count,scratch,bytes)!=NUS_BLOCK_IO_OK ||
        !durable_flush(durable))
        return NUS_FS_JOURNAL_DEVICE;
    memset(scratch,0,(size_t)d->block_size);
    if (nus_block_device_write(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK ||
        !durable_flush(durable))
        return NUS_FS_JOURNAL_DEVICE;
    *replayed_sequence=sequence;
    return NUS_FS_JOURNAL_OK;
}
