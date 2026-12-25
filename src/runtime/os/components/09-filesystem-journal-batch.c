#include "09-filesystem-journal-batch.h"
#include <string.h>

#define BATCH_HEADER_BYTES 160u
#define BATCH_VERSION 2u
#define BATCH_COMMITTED 2u
#define DESC_OFFSET 48u
#define DESC_BYTES 24u

static void bput32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static void bput64(uint8_t *p, uint64_t v) {
    for (unsigned i=0u;i<8u;++i) p[i]=(uint8_t)(v>>(i*8u));
}
static uint32_t bget32(const uint8_t *p) {
    return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);
}
static uint64_t bget64(const uint8_t *p) {
    uint64_t v=0u; for(unsigned i=0u;i<8u;++i) v|=(uint64_t)p[i]<<(i*8u); return v;
}
static uint32_t batch_crc(const uint8_t *p,size_t n) {
    uint32_t c=0xffffffffu;
    for(size_t i=0u;i<n;++i){c^=p[i];for(unsigned j=0u;j<8u;++j)c=(c>>1)^(0xedb88320u&(uint32_t)-(int32_t)(c&1u));}
    return ~c;
}
static int batch_bytes_zero(const uint8_t *p, size_t n) {
    for (size_t i = 0u; i < n; ++i)
        if (p[i] != 0u) return 0;
    return 1;
}
static int batch_header_reserved_zero(const uint8_t *header,
                                     size_t block_size) {
    if (block_size < BATCH_HEADER_BYTES ||
        !batch_bytes_zero(header + 36u, 4u) ||
        !batch_bytes_zero(header + 144u, 16u))
        return 0;
    return block_size == BATCH_HEADER_BYTES ||
        batch_bytes_zero(header + BATCH_HEADER_BYTES,
                         block_size - BATCH_HEADER_BYTES);
}
static int batch_flush(const nus_fs_journal_durable_device *d) {
    return d->flush(d->flush_context)==0;
}
static nus_fs_journal_result validate_batch(
    const nus_block_device *d,uint64_t jlba,uint64_t jblocks,
    const nus_fs_journal_target *t,size_t n,
    const nus_fs_journal_range *allowed,size_t allowed_count,
    uint64_t *total) {
    uint64_t offset=0u;
    if(!d||!d->block_size||d->block_size<BATCH_HEADER_BYTES||
       !d->total_blocks||!d->read_blocks||!d->write_blocks||
       jlba>=d->total_blocks||jblocks<2u||jblocks>d->total_blocks-jlba||
       !t||n==0u||n>NUS_FS_JOURNAL_BATCH_MAX_TARGETS)
        return NUS_FS_JOURNAL_INVALID;
    if ((allowed == 0 && allowed_count != 0u) ||
        (allowed != 0 && allowed_count == 0u))
        return NUS_FS_JOURNAL_INVALID;
    for (size_t i = 0u; i < allowed_count; ++i) {
        if (allowed[i].block_count == 0u ||
            allowed[i].start_lba >= d->total_blocks ||
            allowed[i].block_count > d->total_blocks - allowed[i].start_lba ||
            (allowed[i].start_lba < jlba + jblocks &&
             jlba < allowed[i].start_lba + allowed[i].block_count))
            return NUS_FS_JOURNAL_RANGE;
        for (size_t j = 0u; j < i; ++j) {
            if (allowed[i].start_lba <
                    allowed[j].start_lba + allowed[j].block_count &&
                allowed[j].start_lba <
                    allowed[i].start_lba + allowed[i].block_count)
                return NUS_FS_JOURNAL_RANGE;
        }
    }
    for(size_t i=0u;i<n;++i) {
        if(!t[i].block_count||t[i].target_lba>=d->total_blocks||
           t[i].block_count>d->total_blocks-t[i].target_lba||
           t[i].payload_offset_blocks!=offset) return NUS_FS_JOURNAL_RANGE;
        if(t[i].target_lba<jlba+jblocks&&jlba<t[i].target_lba+t[i].block_count)
            return NUS_FS_JOURNAL_RANGE;
        if (allowed_count != 0u) {
            int contained = 0;
            uint64_t target_end = t[i].target_lba + t[i].block_count;
            for (size_t k = 0u; k < allowed_count; ++k) {
                uint64_t allowed_end =
                    allowed[k].start_lba + allowed[k].block_count;
                if (t[i].target_lba >= allowed[k].start_lba &&
                    target_end <= allowed_end) {
                    contained = 1;
                    break;
                }
            }
            if (!contained) return NUS_FS_JOURNAL_RANGE;
        }
        for(size_t j=0u;j<i;++j)
            if(t[i].target_lba<t[j].target_lba+t[j].block_count&&
               t[j].target_lba<t[i].target_lba+t[i].block_count)
                return NUS_FS_JOURNAL_RANGE;
        if(t[i].block_count>UINT64_MAX-offset) return NUS_FS_JOURNAL_RANGE;
        offset+=t[i].block_count;
    }
    if(offset==0u||offset>=jblocks||offset>SIZE_MAX/(size_t)d->block_size)
        return NUS_FS_JOURNAL_BUFFER_SMALL;
    *total=offset;
    return NUS_FS_JOURNAL_OK;
}
static void encode_batch_header(uint8_t *h,size_t bs,
    const nus_fs_journal_target *t,size_t n,uint64_t total,
    uint64_t seq,uint32_t payload_crc) {
    memset(h,0,bs); memcpy(h,"NUSJNB02",8u);
    bput32(h+8u,BATCH_VERSION); bput32(h+12u,BATCH_COMMITTED);
    bput64(h+16u,seq); bput64(h+24u,total); bput32(h+32u,(uint32_t)n);
    bput32(h+40u,payload_crc);
    for(size_t i=0u;i<n;++i) {
        uint8_t *p=h+DESC_OFFSET+i*DESC_BYTES;
        bput64(p,t[i].target_lba); bput64(p+8u,t[i].block_count);
        bput64(p+16u,t[i].payload_offset_blocks);
    }
    bput32(h+44u,0u); bput32(h+44u,batch_crc(h,BATCH_HEADER_BYTES));
}
static nus_fs_journal_result decode_batch_header(
    const nus_block_device *d,uint64_t jlba,uint64_t jblocks,
    uint8_t *h,const uint8_t *payload,size_t payload_capacity,
    nus_fs_journal_target *targets,size_t *target_count,
    const nus_fs_journal_range *allowed,size_t allowed_count,
    uint64_t *total,uint64_t *sequence) {
    uint32_t stored,actual,n;
    nus_fs_journal_result v;
    if(memcmp(h,"NUSJNB02",8u)!=0){*sequence=0u;return NUS_FS_JOURNAL_OK;}
    if(bget32(h+8u)!=BATCH_VERSION||bget32(h+12u)!=BATCH_COMMITTED ||
       !batch_header_reserved_zero(h,(size_t)d->block_size))
        return NUS_FS_JOURNAL_CORRUPT;
    stored=bget32(h+44u); bput32(h+44u,0u);
    actual=batch_crc(h,BATCH_HEADER_BYTES); bput32(h+44u,stored);
    if(stored!=actual)return NUS_FS_JOURNAL_CORRUPT;
    n=bget32(h+32u);
    if(n==0u||n>NUS_FS_JOURNAL_BATCH_MAX_TARGETS)return NUS_FS_JOURNAL_CORRUPT;
    *target_count=(size_t)n;
    for(size_t i=0u;i<*target_count;++i){
        const uint8_t *p=h+DESC_OFFSET+i*DESC_BYTES;
        targets[i].target_lba=bget64(p);
        targets[i].block_count=bget64(p+8u);
        targets[i].payload_offset_blocks=bget64(p+16u);
    }
    v=validate_batch(d,jlba,jblocks,targets,*target_count,allowed,allowed_count,total);
    if(v!=NUS_FS_JOURNAL_OK||*total!=bget64(h+24u))return NUS_FS_JOURNAL_CORRUPT;
    if(*total>SIZE_MAX/(size_t)d->block_size||
       payload_capacity<(size_t)(*total*(uint64_t)d->block_size))
        return NUS_FS_JOURNAL_BUFFER_SMALL;
    if(batch_crc(payload,(size_t)(*total*(uint64_t)d->block_size))!=bget32(h+40u))
        return NUS_FS_JOURNAL_CORRUPT;
    *sequence=bget64(h+16u);
    if(!*sequence)return NUS_FS_JOURNAL_CORRUPT;
    return NUS_FS_JOURNAL_OK;
}
nus_fs_journal_result nus_fs_journal_batch_commit_durable(
    const nus_fs_journal_durable_device *durable,uint64_t jlba,uint64_t jblocks,
    const nus_fs_journal_target *targets,size_t target_count,
    const uint8_t *payload,size_t payload_capacity,uint64_t sequence,
    uint8_t *scratch,size_t scratch_capacity) {
    const nus_block_device *d; uint64_t total=0u; size_t bytes;
    nus_fs_journal_result v;
    if(!durable||!durable->device||!durable->flush||!payload||!scratch||!sequence)
        return NUS_FS_JOURNAL_INVALID;
    d=durable->device;
    v=validate_batch(d,jlba,jblocks,targets,target_count,0,0u,&total);
    if(v!=NUS_FS_JOURNAL_OK)return v;
    if(total>SIZE_MAX/(size_t)d->block_size)return NUS_FS_JOURNAL_BUFFER_SMALL;
    bytes=(size_t)(total*(uint64_t)d->block_size);
    if(payload_capacity<bytes||scratch_capacity<(size_t)d->block_size)
        return NUS_FS_JOURNAL_BUFFER_SMALL;
    if(nus_block_device_read(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    if(memcmp(scratch,"NUSJNL01",8u)==0||memcmp(scratch,"NUSJNB02",8u)==0)
        return NUS_FS_JOURNAL_SEQUENCE;
    /* Never overwrite an unknown/corrupt journal header. Mount's strict
       recovery path accepts only an all-zero empty header or a valid v2
       committed record; commit must enforce the same empty-slot contract. */
    if(!batch_bytes_zero(scratch,(size_t)d->block_size))
        return NUS_FS_JOURNAL_CORRUPT;
    if(nus_block_device_write(d,jlba+1u,total,payload,bytes)!=NUS_BLOCK_IO_OK||
       !batch_flush(durable))return NUS_FS_JOURNAL_DEVICE;
    encode_batch_header(scratch,(size_t)d->block_size,targets,target_count,total,
                        sequence,batch_crc(payload,bytes));
    if(nus_block_device_write(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK||
       !batch_flush(durable))return NUS_FS_JOURNAL_DEVICE;
    for(size_t i=0u;i<target_count;++i){
        size_t off=(size_t)(targets[i].payload_offset_blocks*(uint64_t)d->block_size);
        size_t len=(size_t)(targets[i].block_count*(uint64_t)d->block_size);
        if(nus_block_device_write(d,targets[i].target_lba,targets[i].block_count,
                                  payload+off,len)!=NUS_BLOCK_IO_OK)
            return NUS_FS_JOURNAL_DEVICE;
    }
    if(!batch_flush(durable))return NUS_FS_JOURNAL_DEVICE;
    memset(scratch,0,(size_t)d->block_size);
    if(nus_block_device_write(d,jlba,1u,scratch,scratch_capacity)!=NUS_BLOCK_IO_OK||
       !batch_flush(durable))return NUS_FS_JOURNAL_DEVICE;
    return NUS_FS_JOURNAL_OK;
}
static nus_fs_journal_result batch_recover_durable_impl(
    const nus_fs_journal_durable_device *durable,uint64_t jlba,uint64_t jblocks,
    const nus_fs_journal_range *allowed,size_t allowed_count,int strict_magic,
    uint8_t *payload,size_t payload_capacity,uint8_t *header,size_t header_capacity,
    uint64_t *replayed_sequence) {
    const nus_block_device *d; nus_fs_journal_target targets[NUS_FS_JOURNAL_BATCH_MAX_TARGETS];
    size_t n=0u,bytes; uint64_t total=0u,seq=0u; nus_fs_journal_result v;
    if(!durable||!durable->device||!durable->flush||!payload||!header||!replayed_sequence)
        return NUS_FS_JOURNAL_INVALID;
    d=durable->device;
    if(!d->block_size||!d->total_blocks||!d->read_blocks||!d->write_blocks||
       header_capacity<(size_t)d->block_size||d->block_size<BATCH_HEADER_BYTES||
       jlba>=d->total_blocks||jblocks<2u||jblocks>d->total_blocks-jlba)
        return NUS_FS_JOURNAL_INVALID;
    *replayed_sequence=0u;
    if(nus_block_device_read(d,jlba,1u,header,header_capacity)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    if(memcmp(header,"NUSJNB02",8u)!=0) {
        if (strict_magic && !batch_bytes_zero(header, (size_t)d->block_size))
            return NUS_FS_JOURNAL_CORRUPT;
        return NUS_FS_JOURNAL_OK;
    }
    /* First validate descriptor geometry using the header; payload CRC follows the read. */
    if(bget32(header+8u)!=BATCH_VERSION||bget32(header+12u)!=BATCH_COMMITTED ||
       !batch_header_reserved_zero(header,(size_t)d->block_size))
        return NUS_FS_JOURNAL_CORRUPT;
    {
        uint32_t saved=bget32(header+44u); bput32(header+44u,0u);
        v=batch_crc(header,BATCH_HEADER_BYTES); bput32(header+44u,saved);
        if(saved!=v)return NUS_FS_JOURNAL_CORRUPT;
    }
    n=(size_t)bget32(header+32u);
    if(n==0u||n>NUS_FS_JOURNAL_BATCH_MAX_TARGETS)return NUS_FS_JOURNAL_CORRUPT;
    for(size_t i=0u;i<n;++i){
        const uint8_t *p=header+DESC_OFFSET+i*DESC_BYTES;
        targets[i].target_lba=bget64(p); targets[i].block_count=bget64(p+8u);
        targets[i].payload_offset_blocks=bget64(p+16u);
    }
    v=validate_batch(d,jlba,jblocks,targets,n,allowed,allowed_count,&total);
    if(v!=NUS_FS_JOURNAL_OK||total!=bget64(header+24u))return NUS_FS_JOURNAL_CORRUPT;
    if(total>SIZE_MAX/(size_t)d->block_size)return NUS_FS_JOURNAL_BUFFER_SMALL;
    bytes=(size_t)(total*(uint64_t)d->block_size);
    if(payload_capacity<bytes)return NUS_FS_JOURNAL_BUFFER_SMALL;
    if(nus_block_device_read(d,jlba+1u,total,payload,bytes)!=NUS_BLOCK_IO_OK)
        return NUS_FS_JOURNAL_DEVICE;
    v=decode_batch_header(d,jlba,jblocks,header,payload,payload_capacity,
                          targets,&n,allowed,allowed_count,&total,&seq);
    if(v!=NUS_FS_JOURNAL_OK)return v;
    for(size_t i=0u;i<n;++i){
        size_t off=(size_t)(targets[i].payload_offset_blocks*(uint64_t)d->block_size);
        size_t len=(size_t)(targets[i].block_count*(uint64_t)d->block_size);
        if(nus_block_device_write(d,targets[i].target_lba,targets[i].block_count,
                                  payload+off,len)!=NUS_BLOCK_IO_OK)
            return NUS_FS_JOURNAL_DEVICE;
    }
    if(!batch_flush(durable))return NUS_FS_JOURNAL_DEVICE;
    memset(header,0,(size_t)d->block_size);
    if(nus_block_device_write(d,jlba,1u,header,header_capacity)!=NUS_BLOCK_IO_OK||
       !batch_flush(durable))return NUS_FS_JOURNAL_DEVICE;
    *replayed_sequence=seq;
    return NUS_FS_JOURNAL_OK;
}

nus_fs_journal_result nus_fs_journal_batch_recover_durable(
    const nus_fs_journal_durable_device *durable,uint64_t jlba,uint64_t jblocks,
    uint8_t *payload,size_t payload_capacity,uint8_t *header,size_t header_capacity,
    uint64_t *replayed_sequence) {
    return batch_recover_durable_impl(durable,jlba,jblocks,0,0u,0,payload,
        payload_capacity,header,header_capacity,replayed_sequence);
}

nus_fs_journal_result nus_fs_journal_batch_recover_durable_scoped(
    const nus_fs_journal_durable_device *durable,uint64_t jlba,uint64_t jblocks,
    const nus_fs_journal_range *allowed,size_t allowed_count,
    uint8_t *payload,size_t payload_capacity,uint8_t *header,size_t header_capacity,
    uint64_t *replayed_sequence) {
    if (allowed == 0 || allowed_count == 0u)
        return NUS_FS_JOURNAL_INVALID;
    return batch_recover_durable_impl(durable,jlba,jblocks,allowed,
        allowed_count,1,payload,payload_capacity,header,header_capacity,
        replayed_sequence);
}
