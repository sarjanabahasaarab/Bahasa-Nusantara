#include "virtio-block-device.h"
#include "virtio-block-root-mount.h"
#include "virtio-pci-features.h"
#include "09-multiboot2-root-mount.h"
#include "20-fs-mount-v3-partuuid.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN
#include "uji_fs_mount_v3_partuuid.c"
#undef NUS_FS_MOUNT_V3_PARTUUID_NO_MAIN

typedef struct {
    uint8_t *disk;
    size_t bytes;
    nus_virtio_blk_block_device *adapter;
    uint64_t ticks;
    unsigned reads, writes, flushes;
    uint32_t device_select, driver_select, driver_features[2];
    uint8_t status;
} fixture;

static int sync_dma(void *p,uint64_t a,uintptr_t v,uint32_t n,nus_dma_direction d) {
    (void)p; assert(a && v && n);
    assert(d==NUS_DMA_TO_DEVICE || d==NUS_DMA_FROM_DEVICE || d==NUS_DMA_BIDIRECTIONAL);
    return 0;
}
static int barrier(void *p) { (void)p; return 0; }
static int notify(void *p,uint32_t o,uint8_t w,uint64_t v) {
    (void)p; assert(o==8u && w==2u && v==0u); return 0;
}
static int cfg_read(void *p,uint32_t o,uint8_t w,uint64_t *v) {
    fixture *f=p; if(!v) return -1;
    if(o==20u && w==1u) { *v=f->status; return 0; }
    if(o==4u && w==4u) { *v=f->device_select==0u ? (UINT32_C(1)<<NUS_VIRTIO_BLK_F_FLUSH) : 0u; return 0; }
    if(o==12u && w==4u) { *v=f->driver_features[f->driver_select]; return 0; }
    return -1;
}
static int cfg_write(void *p,uint32_t o,uint8_t w,uint64_t v) {
    fixture *f=p;
    if(o==0u && w==4u && v<=1u) { f->device_select=(uint32_t)v; return 0; }
    if(o==8u && w==4u && v<=1u) { f->driver_select=(uint32_t)v; return 0; }
    if(o==12u && w==4u && v<=UINT32_MAX) { f->driver_features[f->driver_select]=(uint32_t)v; return 0; }
    if(o==20u && w==1u && v<=UINT8_MAX) { f->status=(uint8_t)v; return 0; }
    return -1;
}
static uint64_t clock_now(void *p) { return ((fixture *)p)->ticks; }
static int yield_device(void *p) {
    fixture *f=p; nus_virtio_blk_block_device *a=f->adapter;
    uint64_t offset=a->request.header.sector*(uint64_t)BS;
    uint32_t n=a->request.data_length;
    uint8_t *dma=(uint8_t *)a->data_memory.virtual_address;
    ++f->ticks;
    if(a->request.operation==NUS_VIRTIO_BLK_T_IN) {
        assert(n && offset<=f->bytes && n<=f->bytes-(size_t)offset);
        memcpy(dma,f->disk+(size_t)offset,n); ++f->reads;
    } else if(a->request.operation==NUS_VIRTIO_BLK_T_OUT) {
        assert(n && offset<=f->bytes && n<=f->bytes-(size_t)offset);
        memcpy(f->disk+(size_t)offset,dma,n); ++f->writes;
    } else ++f->flushes;
    *(uint8_t *)a->status_memory.virtual_address=NUS_VIRTIO_BLK_S_OK;
    uint16_t slot=(uint16_t)(a->queue->last_used_index%a->queue->queue_size);
    a->queue->used_ring[slot].id=a->request.descriptor_head;
    a->queue->used_ring[slot].length=a->request.operation==NUS_VIRTIO_BLK_T_IN ? n+1u : 1u;
    *a->queue->used_index=(uint16_t)(a->queue->last_used_index+1u);
    return 0;
}

int main(void) {
    _Alignas(16) static uint8_t qmem[256],hmem[16],dmem[4096],smem[1];
    _Alignas(16) static uint8_t gs[BS],gp[BS],gb[BS],gep[BS],geb[BS];
    static uint16_t owners[8];
    static disk_t image;
    nus_fs_v3_format_layout layout;
    nus_dma_buffer qdma={0x400000u,(uintptr_t)qmem,sizeof(qmem),NULL};
    nus_dma_buffer hdma={0x410000u,(uintptr_t)hmem,sizeof(hmem),NULL};
    nus_dma_buffer ddma={0x420000u,(uintptr_t)dmem,sizeof(dmem),NULL};
    nus_dma_buffer sdma={0x430000u,(uintptr_t)smem,sizeof(smem),NULL};
    nus_virtio_queue_ops qops={barrier,barrier};
    nus_virtio_split_queue queue;
    nus_virtio_descriptor_pool pool;
    nus_virtio_blk_block_device adapter;
    nus_block_device parent;
    nus_virtio_pci_common_io common={56u,cfg_read,cfg_write,NULL};
    nus_dma_sync_ops sync={sync_dma,sync_dma};
    nus_virtio_notify_io notify_io;
    nus_virtio_pci_queue_config qc;
    fixture f;
    uint64_t accepted=0u;
    nus_gpt_device_workspace gpt={gs,sizeof(gs),gp,sizeof(gp),gb,sizeof(gb),gep,sizeof(gep),geb,sizeof(geb)};
    nus_partition_block_device_context part_ctx;
    nus_block_device part_dev;
    nus_gpt_partition_info part;
    nus_fs_v3_mount mount;
    nus_fs_inode_v2_slot inode_slots[16],candidate_inode_slots[16];
    nus_fs_inode_v2_table inode_table={inode_slots,16u,0u};
    nus_fs_directory_entry directory_entries[64],candidate_directory_entries[64];
    nus_fs_directory_table directories;
    uint8_t journal_payload[(JOURNAL_BLOCKS-1u)*BS],journal_header[BS];
    uint8_t bitmap[NB/8u],io[BS],inode_scratch[INODE_BLOCKS*BS];
    uint8_t directory_scratch[DIR_BLOCKS*BS],extent_map[BS],claim_bitmap[NB/8u];
    nus_fs_data_extent extents[8];
    uint64_t sequence=0u;
    nus_gpt_status ps=NUS_GPT_INVALID_ARGUMENT;
    nus_fs_v3_mount_result fs=NUS_FS_V3_MOUNT_INVALID;
    const char cmd[]="console=ttyS0 root=PARTUUID=12345678-9abc-4def-8123-456789abcdef";
    uint8_t mbi[128];
    size_t tag_size=8u+sizeof(cmd),aligned=(tag_size+7u)&~(size_t)7u,total=8u+aligned+8u;
    nus_mb2_root_mount_workspace w;
    nus_block_device mismatched_parent;

    initialize_disk(&image,&layout);
    memset(&parent_disk,0,sizeof(parent_disk)); parent_disk.fail_lba=-1;
    memcpy(parent_disk.bytes+(size_t)PARTITION_START*BS,image.bytes,sizeof(image.bytes));
    make_parent_gpt();
    memset(&f,0,sizeof(f)); f.disk=parent_disk.bytes; f.bytes=sizeof(parent_disk.bytes);
    f.status=NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER;
    common.context=&f;
    assert(nus_virtio_pci_negotiate_features(&common,UINT64_C(1)<<NUS_VIRTIO_BLK_F_FLUSH,UINT64_C(1)<<NUS_VIRTIO_BLK_F_FLUSH,&accepted)==0);
    assert(cfg_write(&f,20u,1u,(uint8_t)(f.status|NUS_VIRTIO_STATUS_DRIVER_OK))==0);
    notify_io=(nus_virtio_notify_io){64u,4u,notify,barrier,&f};
    assert(nus_virtio_split_queue_init(&qdma,8u,&qops,&f,&queue)==0);
    assert(nus_virtio_descriptor_pool_init(&queue,owners,8u,&pool)==0);
    qc=(nus_virtio_pci_queue_config){0u,8u,0x400000u,0x400080u,0x400094u,2u};
    assert(nus_virtio_blk_block_device_init(&adapter,&parent,&queue,&pool,&qdma,&hdma,&ddma,&sdma,&common,&sync,&f,&notify_io,&qc,clock_now,yield_device,&f,PARENT_BLOCKS,10000u)==0);
    f.adapter=&adapter;

    memset(&mount,0,sizeof(mount)); memset(inode_slots,0,sizeof(inode_slots));
    assert(nus_fs_directory_table_init(&directories,directory_entries,64u)==NUS_FS_DIR_OK);
    memset(mbi,0,sizeof(mbi)); put32le(mbi,(uint32_t)total); put32le(mbi+4u,0u);
    put32le(mbi+8u,1u); put32le(mbi+12u,(uint32_t)tag_size); memcpy(mbi+16u,cmd,sizeof(cmd));
    put32le(mbi+8u+aligned,0u); put32le(mbi+12u+aligned,8u);
    w=(nus_mb2_root_mount_workspace){
        .parent_device=&parent,.gpt_workspace=&gpt,.parent_flush_context=&adapter,
        .parent_flush=(nus_partition_flush_fn)nus_virtio_blk_block_device_flush,
        .partition_context=&part_ctx,.partition_device=&part_dev,.partition=&part,
        .journal_payload_scratch=journal_payload,.journal_payload_capacity=sizeof(journal_payload),
        .journal_header_scratch=journal_header,.journal_header_capacity=sizeof(journal_header),
        .bitmap_buffer=bitmap,.bitmap_capacity=sizeof(bitmap),.io_scratch=io,.io_scratch_capacity=sizeof(io),
        .inode_scratch=inode_scratch,.inode_scratch_capacity=sizeof(inode_scratch),
        .directory_scratch=directory_scratch,.directory_scratch_capacity=sizeof(directory_scratch),
        .extent_map_scratch=extent_map,.extent_map_scratch_capacity=sizeof(extent_map),
        .extent_scratch=extents,.extent_capacity=8u,.extent_claim_bitmap=claim_bitmap,
        .extent_claim_bitmap_capacity=sizeof(claim_bitmap),.mount=&mount,.inode_table=&inode_table,
        .candidate_inode_slots=candidate_inode_slots,.candidate_inode_capacity=16u,
        .directories=&directories,.candidate_directory_entries=candidate_directory_entries,
        .candidate_directory_capacity=64u,.replayed_sequence=&sequence,
        .partition_status=&ps,.filesystem_status=&fs
    };
    /* Refuse a device view that does not point at this adapter. */
    mismatched_parent=parent;
    mismatched_parent.context=&f;
    assert(nus_virtio_blk_mount_multiboot2_root(&adapter,&mismatched_parent,mbi,total,&w)==
           NUS_VIRTIO_ROOT_MOUNT_DEVICE_MISMATCH);
    /* Refuse a device without the negotiated durable-flush contract. */
    f.driver_features[0]=0u;
    assert(nus_virtio_blk_mount_multiboot2_root(&adapter,&parent,mbi,total,&w)==
           NUS_VIRTIO_ROOT_MOUNT_FLUSH_UNAVAILABLE);
    f.driver_features[0]=(uint32_t)(UINT32_C(1)<<NUS_VIRTIO_BLK_F_FLUSH);
    /* The native bridge refuses a busy adapter before touching the root. */
    adapter.state=NUS_VIRTIO_BLK_DEVICE_BUSY;
    assert(nus_virtio_blk_mount_multiboot2_root(&adapter,&parent,mbi,total,&w)==
           NUS_VIRTIO_ROOT_MOUNT_DEVICE_NOT_READY);
    adapter.state=NUS_VIRTIO_BLK_DEVICE_READY;
    {
        nus_virtio_root_mount_result root_result =
            nus_virtio_blk_mount_multiboot2_root(&adapter,&parent,mbi,total,&w);
        if (root_result != NUS_VIRTIO_ROOT_MOUNT_OK)
            fprintf(stderr,"root mount failed: result=%d gpt=%d fs=%d reads=%u writes=%u flushes=%u adapter=%u\\n",
                    (int)root_result,(int)ps,(int)fs,f.reads,f.writes,f.flushes,(unsigned)adapter.state);
        assert(root_result == NUS_VIRTIO_ROOT_MOUNT_OK);
    }
    assert(ps==NUS_GPT_OK && fs==NUS_FS_V3_MOUNT_OK);
    assert(part.first_lba==PARTITION_START && part.block_count==NB);
    assert(mount.mounted==1u && inode_table.count==2u && directories.count==1u);
    assert(nus_fs_directory_find(&directories,1u,"file.txt",8u)!=NULL);
    assert(f.reads>0u);
    assert(nus_partition_block_device_flush(&part_ctx)==0 && f.flushes==1u);
    assert(adapter.state==NUS_VIRTIO_BLK_DEVICE_READY);
    puts("[LULUS] VirtIO -> GPT PARTUUID -> Multiboot2 root -> NUSFS v3 durable mount.");
    return 0;
}
