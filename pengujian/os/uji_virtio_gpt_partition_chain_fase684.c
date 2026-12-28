#include "virtio-block-device.h"
#include "virtio-pci-features.h"
#include "../../src/runtime/os/components/20-gpt-partition-device.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SECTOR 512u
#define DISK_SECTORS 400u
#define DISK_BYTES ((size_t)SECTOR * DISK_SECTORS)

typedef struct {
    nus_virtio_blk_block_device *adapter;
    uint8_t disk[DISK_BYTES];
    uint64_t ticks;
    unsigned notifications;
    unsigned reads;
    unsigned writes;
    unsigned flushes;
    uint32_t device_feature_select;
    uint32_t driver_feature_select;
    uint32_t driver_features[2];
    uint8_t device_status;
} fake_controller;

static int sync_range(void *ctx,uint64_t p,uintptr_t v,uint32_t n,nus_dma_direction d) {
    (void)ctx; assert(p && v && n);
    assert(d==NUS_DMA_TO_DEVICE || d==NUS_DMA_FROM_DEVICE || d==NUS_DMA_BIDIRECTIONAL);
    return 0;
}
static int barrier(void *ctx) { (void)ctx; return 0; }
static int notify_write(void *ctx,uint32_t off,uint8_t width,uint64_t value) {
    fake_controller *f=ctx;
    assert(off==8u && width==2u && value==0u);
    ++f->notifications; return 0;
}
static int common_read(void *ctx,uint32_t off,uint8_t width,uint64_t *value) {
    fake_controller *f=ctx;
    if (!value) return -1;
    if (off==20u && width==1u) { *value=f->device_status; return 0; }
    if (off==4u && width==4u) {
        *value=f->device_feature_select==0u ? (UINT32_C(1)<<NUS_VIRTIO_BLK_F_FLUSH) : 0u;
        return 0;
    }
    if (off==12u && width==4u) { *value=f->driver_features[f->driver_feature_select&1u]; return 0; }
    return -1;
}
static int common_write(void *ctx,uint32_t off,uint8_t width,uint64_t value) {
    fake_controller *f=ctx;
    if (off==0u && width==4u && value<=1u) { f->device_feature_select=(uint32_t)value; return 0; }
    if (off==8u && width==4u && value<=1u) { f->driver_feature_select=(uint32_t)value; return 0; }
    if (off==12u && width==4u && value<=UINT32_MAX) {
        f->driver_features[f->driver_feature_select&1u]=(uint32_t)value; return 0;
    }
    if (off==20u && width==1u && value<=UINT8_MAX) { f->device_status=(uint8_t)value; return 0; }
    return -1;
}
static uint64_t read_clock(void *ctx) { return ((fake_controller *)ctx)->ticks; }
static int yield_device(void *ctx) {
    fake_controller *f=ctx;
    nus_virtio_blk_block_device *a=f->adapter;
    const uint64_t lba=a->request.header.sector;
    const uint32_t bytes=a->request.data_length;
    uint8_t *dma=(uint8_t *)a->data_memory.virtual_address;
    ++f->ticks;
    if (a->request.operation==NUS_VIRTIO_BLK_T_IN) {
        assert(bytes && lba<DISK_SECTORS && bytes<=DISK_BYTES-(size_t)lba*SECTOR);
        memcpy(dma,f->disk+(size_t)lba*SECTOR,bytes); ++f->reads;
    } else if (a->request.operation==NUS_VIRTIO_BLK_T_OUT) {
        assert(bytes && lba<DISK_SECTORS && bytes<=DISK_BYTES-(size_t)lba*SECTOR);
        memcpy(f->disk+(size_t)lba*SECTOR,dma,bytes); ++f->writes;
    } else {
        ++f->flushes;
    }
    *(uint8_t *)a->status_memory.virtual_address=NUS_VIRTIO_BLK_S_OK;
    {
        uint16_t slot=(uint16_t)(a->queue->last_used_index%a->queue->queue_size);
        a->queue->used_ring[slot].id=a->request.descriptor_head;
        a->queue->used_ring[slot].length=
            a->request.operation==NUS_VIRTIO_BLK_T_IN ? bytes+1u : 1u;
        *a->queue->used_index=(uint16_t)(a->queue->last_used_index+1u);
    }
    return 0;
}
static void put32(uint8_t *p,uint32_t v) {
    p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);p[2]=(uint8_t)(v>>16);p[3]=(uint8_t)(v>>24);
}
static void put64(uint8_t *p,uint64_t v) { put32(p,(uint32_t)v);put32(p+4u,(uint32_t)(v>>32)); }
static void make_header(uint8_t *s,uint64_t current,uint64_t backup,uint64_t entries) {
    memset(s,0,SECTOR);memcpy(s,"EFI PART",8u);put32(s+8u,0x00010000u);put32(s+12u,92u);
    put64(s+24u,current);put64(s+32u,backup);put64(s+40u,34u);put64(s+48u,397u);
    memset(s+56u,0xA5,16u);put64(s+72u,entries);put32(s+80u,4u);put32(s+84u,128u);
}
static void refresh_crc(uint8_t *s) {
    put32(s+16u,0u);put32(s+16u,nus_gpt_crc32(s,92u));
}
static void make_disk(fake_controller *f) {
    uint8_t *mbr=f->disk,*primary=f->disk+SECTOR,*backup=f->disk+(DISK_SECTORS-1u)*SECTOR;
    uint8_t *pe=f->disk+2u*SECTOR,*be=f->disk+(DISK_SECTORS-2u)*SECTOR;
    static const uint8_t guid[16]={0x78,0x56,0x34,0x12,0xBC,0x9A,0xEF,0x4D,0x81,0x23,0x45,0x67,0x89,0xAB,0xCD,0xEF};
    memset(f->disk,0,sizeof(f->disk));
    mbr[446u+4u]=0xEEu;put32(mbr+446u+8u,1u);put32(mbr+446u+12u,399u);mbr[510]=0x55u;mbr[511]=0xAAu;
    make_header(primary,1u,DISK_SECTORS-1u,2u);
    make_header(backup,DISK_SECTORS-1u,1u,DISK_SECTORS-2u);
    memset(pe,0,SECTOR);pe[0]=0xA2u;memcpy(pe+16u,guid,16u);put64(pe+32u,34u);put64(pe+40u,300u);
    memcpy(be,pe,SECTOR);
    put32(primary+88u,nus_gpt_crc32(pe,SECTOR));refresh_crc(primary);
    put32(backup+88u,nus_gpt_crc32(be,SECTOR));refresh_crc(backup);
}
int main(void) {
    _Alignas(16) static uint8_t qmem[256],hmem[16],dmem[4096],smem[1];
    _Alignas(16) static uint8_t sector[SECTOR],ph[SECTOR],bh[SECTOR],pe[SECTOR],be[SECTOR];
    static uint16_t owners[8];
    nus_dma_buffer qdma={0x400000u,(uintptr_t)qmem,sizeof(qmem),NULL};
    nus_dma_buffer hdma={0x410000u,(uintptr_t)hmem,sizeof(hmem),NULL};
    nus_dma_buffer ddma={0x420000u,(uintptr_t)dmem,sizeof(dmem),NULL};
    nus_dma_buffer sdma={0x430000u,(uintptr_t)smem,sizeof(smem),NULL};
    nus_virtio_queue_ops qops={barrier,barrier};
    nus_virtio_split_queue queue; nus_virtio_descriptor_pool pool;
    nus_virtio_blk_block_device adapter; nus_block_device physical;
    nus_virtio_pci_common_io common={56u,common_read,common_write,NULL};
    nus_dma_sync_ops sync={sync_range,sync_range};
    nus_virtio_notify_io notify; nus_virtio_pci_queue_config qc;
    nus_gpt_device_workspace ws={sector,sizeof(sector),ph,sizeof(ph),bh,sizeof(bh),pe,sizeof(pe),be,sizeof(be)};
    nus_partition_block_device_context slice_ctx; nus_block_device slice;
    nus_gpt_partition_info partition;
    fake_controller fake; uint8_t write_data[SECTOR],read_data[SECTOR];
    uint64_t accepted_features=0u;
    const char uuid[]="12345678-9abc-4def-8123-456789abcdef";
    memset(&fake,0,sizeof(fake));make_disk(&fake);
    fake.device_status=NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER;
    common.context=&fake;
    assert(nus_virtio_pci_negotiate_features(&common,
        UINT64_C(1)<<NUS_VIRTIO_BLK_F_FLUSH,
        UINT64_C(1)<<NUS_VIRTIO_BLK_F_FLUSH,&accepted_features)==0);
    assert(accepted_features==(UINT64_C(1)<<NUS_VIRTIO_BLK_F_FLUSH));
    assert(common_write(&fake,20u,1u,(uint8_t)(fake.device_status|NUS_VIRTIO_STATUS_DRIVER_OK))==0);
    notify=(nus_virtio_notify_io){64u,4u,notify_write,barrier,&fake};
    assert(nus_virtio_split_queue_init(&qdma,8u,&qops,&fake,&queue)==0);
    assert(nus_virtio_descriptor_pool_init(&queue,owners,8u,&pool)==0);
    qc=(nus_virtio_pci_queue_config){0u,8u,0x400000u,0x400080u,0x400094u,2u};
    assert(nus_virtio_blk_block_device_init(&adapter,&physical,&queue,&pool,
        &qdma,&hdma,&ddma,&sdma,&common,&sync,&fake,&notify,&qc,
        read_clock,yield_device,&fake,DISK_SECTORS,1000u)==0);
    fake.adapter=&adapter;
    assert(nus_gpt_open_partition_by_partuuid(&physical,uuid,sizeof(uuid)-1u,
        &ws,&adapter,(nus_partition_flush_fn)nus_virtio_blk_block_device_flush,
        &slice_ctx,&slice,&partition)==NUS_GPT_OK);
    assert(partition.first_lba==34u && partition.last_lba==300u && slice.total_blocks==267u);
    memset(write_data,0x6Du,sizeof(write_data));memset(read_data,0,sizeof(read_data));
    assert(nus_block_device_write(&slice,20u,1u,write_data,sizeof(write_data))==NUS_BLOCK_IO_OK);
    assert(memcmp(fake.disk+54u*SECTOR,write_data,SECTOR)==0);
    assert(nus_block_device_read(&slice,20u,1u,read_data,sizeof(read_data))==NUS_BLOCK_IO_OK);
    assert(memcmp(read_data,write_data,SECTOR)==0);
    assert(nus_partition_block_device_flush(&slice_ctx)==0);
    assert(fake.reads>=5u && fake.writes==1u && fake.flushes==1u);
    assert(nus_block_device_read(&slice,267u,1u,read_data,sizeof(read_data))==NUS_BLOCK_IO_RANGE);
    puts("[LULUS] VirtIO DMA block adapter -> GPT PARTUUID -> bounded partition slice: READ/WRITE/FLUSH.");
    return 0;
}
