#include "virtio-block-activate.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef struct { uint32_t address, identity; uint16_t command; } fake_pci;
typedef struct { uint8_t regs[64]; uint8_t refuse_driver_ok; } fake_mmio;
static uint32_t pci_in32(void *ctx, uint16_t port) {
    fake_pci *p = ctx;
    if (port == NUS_PCI_CONFIG_DATA_PORT) {
        if ((p->address & 0xFCu) == 0u) return p->identity;
        if ((p->address & 0xFCu) == NUS_PCI_COMMAND_OFFSET) return p->command;
    }
    return 0u;
}
static void pci_out32(void *ctx, uint16_t port, uint32_t value) {
    fake_pci *p = ctx;
    if (port == NUS_PCI_CONFIG_ADDRESS_PORT) p->address = value;
}
static uint16_t pci_in16(void *ctx, uint16_t port) {
    (void)port; return ((fake_pci *)ctx)->command;
}
static void pci_out16(void *ctx, uint16_t port, uint16_t value) {
    (void)port; ((fake_pci *)ctx)->command = value;
}
static void lock(void *ctx) { (void)ctx; }
static void unlock(void *ctx) { (void)ctx; }
static int mmio_read(void *ctx, uint32_t off, uint8_t width, uint64_t *v) {
    fake_mmio *m = ctx;
    if (!v || off > sizeof(m->regs) || width > sizeof(m->regs) - off) return -1;
    *v = 0u;
    for (uint8_t i=0;i<width;i++) *v |= (uint64_t)m->regs[off+i] << (8u*i);
    return 0;
}
static int mmio_write(void *ctx, uint32_t off, uint8_t width, uint64_t v) {
    fake_mmio *m = ctx;
    if (off > sizeof(m->regs) || width > sizeof(m->regs) - off) return -1;
    if (off == 20u && width == 1u && m->refuse_driver_ok && (v & NUS_VIRTIO_STATUS_DRIVER_OK)) return 0;
    for (uint8_t i=0;i<width;i++) m->regs[off+i]=(uint8_t)(v>>(8u*i));
    return 0;
}
static int notify_write(void *ctx, uint32_t off, uint8_t width, uint64_t v) {
    (void)ctx; (void)off; (void)width; (void)v; return 0;
}
static int barrier(void *ctx) { (void)ctx; return 0; }
static uint64_t fake_clock(void *ctx) { (void)ctx; return 1u; }
static int fake_yield(void *ctx) { (void)ctx; return 0; }
static int fake_sync(void *ctx, uint64_t p, uintptr_t v, uint32_t n, nus_dma_direction d) { (void)ctx; (void)p; (void)v; (void)n; (void)d; return 0; }
static void store(fake_mmio *m, uint32_t off, uint8_t width, uint64_t v) {
    for (uint8_t i=0;i<width;i++) m->regs[off+i]=(uint8_t)(v>>(8u*i));
}
static void prepare(nus_virtio_blk_dma_resources *r,
                    nus_virtio_blk_block_device *a,
                    nus_virtio_blk_pci_mmio_owner *owner,
                    nus_virtio_blk_pci_binding *binding,
                    fake_mmio *mmio,
                    uint16_t *descriptor_owners,
                    uint8_t queue_mem[4096],
                    uint8_t header_mem[16],
                    uint8_t data_mem[4096],
                    uint8_t status_mem[16]) {
    static nus_virtio_queue_ops qops = {barrier, barrier};
    memset(r,0,sizeof(*r)); memset(a,0,sizeof(*a));
    memset(owner,0,sizeof(*owner)); memset(binding,0,sizeof(*binding));
    r->queue_memory=(nus_dma_buffer){0x100000u,(uintptr_t)queue_mem,4096u,queue_mem};
    r->header_memory=(nus_dma_buffer){0x102000u,(uintptr_t)header_mem,16u,header_mem};
    r->data_memory=(nus_dma_buffer){0x103000u,(uintptr_t)data_mem,4096u,data_mem};
    r->status_memory=(nus_dma_buffer){0x105000u,(uintptr_t)status_mem,16u,status_mem};
    assert(nus_virtio_split_queue_init(&r->queue_memory,8u,&qops,NULL,&r->queue)==0);
    assert(nus_virtio_descriptor_pool_init(&r->queue,descriptor_owners,8u,&r->descriptor_pool)==0);
    r->queue_config=(nus_virtio_pci_queue_config){
        0u,8u,0x100000u,0x100080u,0x100094u,0u
    };
    r->state=NUS_VIRTIO_BLK_DMA_RESOURCES_READY;
    owner->initialized=1u; owner->mapped_mask=1u;
    binding->initialized=1u;
    binding->config_regions.common.virtual_address=(volatile uint8_t *)0x1000u;
    binding->config_regions.device.virtual_address=(volatile uint8_t *)0x2000u;
    binding->notify_region.virtual_address=(volatile uint8_t *)0x3000u;
    binding->common_io=(nus_virtio_pci_common_io){64u,mmio_read,mmio_write,mmio};
    binding->notify_io=(nus_virtio_notify_io){8u,4u,notify_write,barrier,NULL};
    a->state=NUS_VIRTIO_BLK_DEVICE_READY;
    a->queue=&r->queue; a->pool=&r->descriptor_pool;
    a->queue_memory=r->queue_memory; a->header_memory=r->header_memory;
    a->data_memory=r->data_memory; a->status_memory=r->status_memory;
    a->common=binding->common_io; a->notify=binding->notify_io;
    a->queue_config=r->queue_config;
    a->read_clock=fake_clock; a->yield=fake_yield; a->timeout_ticks=100u;
    a->capacity_sectors=128u;
    a->sync_ops=(nus_dma_sync_ops){fake_sync,fake_sync};
    a->completion_slot.request=&a->request;
    a->completion_slot.status_memory=&a->status_memory;
    a->completion_slot.data_memory=&a->data_memory;
    store(mmio,20u,1u,0x0Bu); /* ACKNOWLEDGE | DRIVER | FEATURES_OK */
    store(mmio,22u,2u,0u); store(mmio,24u,2u,8u); store(mmio,28u,2u,1u);
    store(mmio,32u,8u,0x100000u); store(mmio,40u,8u,0x100080u);
    store(mmio,48u,8u,0x1000A4u);
}
int main(void) {
    fake_pci fp={0}; fake_mmio mmio={0};
    nus_pci_io io={&fp,pci_in32,pci_out32,lock,unlock};
    nus_pci_io16 io16={&fp,pci_in16,pci_out16};
    nus_pci_cf8cfc pci;
    nus_virtio_blk_dma_resources resources;
    nus_virtio_blk_block_device adapter;
    nus_virtio_blk_pci_mmio_owner owner;
    nus_virtio_blk_pci_binding binding;
    nus_virtio_blk_activate_report report;
    uint16_t descriptor_owners[8];
    _Alignas(4096) uint8_t qmem[4096];
    _Alignas(16) uint8_t hmem[16], dmem[4096], smem[16];

    fp.identity=(uint32_t)NUS_VIRTIO_PCI_VENDOR_ID |
                ((uint32_t)NUS_VIRTIO_BLK_PCI_DEVICE_ID<<16);
    fp.command=NUS_PCI_COMMAND_MEMORY_SPACE;
    assert(nus_pci_cf8cfc_init(&pci,&io,0u,255u)==0);
    prepare(&resources,&adapter,&owner,&binding,&mmio,descriptor_owners,
            qmem,hmem,dmem,smem);
    assert(nus_virtio_blk_dma_resources_validate(&resources)==1);
    assert(nus_virtio_blk_device_activate(&pci,&io16,0u,3u,0u,
        &owner,&binding,&resources,&adapter,&report)==NUS_VIRTIO_BLK_ACTIVATE_OK);
    assert(report.pci_identity_verified && report.mmio_binding_verified);
    assert(report.dma_resources_verified && report.queue_readback_verified);
    assert(report.features_ok_verified && report.bus_master_enabled);
    assert(report.driver_ok_verified && !report.recovery_required);
    assert((fp.command & (NUS_PCI_COMMAND_MEMORY_SPACE|NUS_PCI_COMMAND_BUS_MASTER))==
           (NUS_PCI_COMMAND_MEMORY_SPACE|NUS_PCI_COMMAND_BUS_MASTER));
    assert(mmio.regs[20u]==0x0Fu);

    /* Reject a stale queue register before enabling Bus Master. */
    fp.command=NUS_PCI_COMMAND_MEMORY_SPACE;
    mmio.regs[20u]=0x0Bu;
    store(&mmio,40u,8u,0xDEADu);
    prepare(&resources,&adapter,&owner,&binding,&mmio,descriptor_owners,
            qmem,hmem,dmem,smem);
    store(&mmio,40u,8u,0xDEADu);
    assert(nus_virtio_blk_device_activate(&pci,&io16,0u,3u,0u,
        &owner,&binding,&resources,&adapter,&report)==NUS_VIRTIO_BLK_ACTIVATE_QUEUE);
    assert((fp.command & NUS_PCI_COMMAND_BUS_MASTER)==0u);

    /* A DRIVER_OK refusal after BME must retain DMA and fail closed. */
    prepare(&resources,&adapter,&owner,&binding,&mmio,descriptor_owners,
            qmem,hmem,dmem,smem);
    fp.command=NUS_PCI_COMMAND_MEMORY_SPACE;
    mmio.refuse_driver_ok=1u;
    assert(nus_virtio_blk_device_activate(&pci,&io16,0u,3u,0u,
        &owner,&binding,&resources,&adapter,&report)==NUS_VIRTIO_BLK_ACTIVATE_DRIVER_OK);
    assert(report.bus_master_enabled && report.recovery_required);
    assert(resources.state==NUS_VIRTIO_BLK_DMA_RESOURCES_FAULTED);
    assert(adapter.state==NUS_VIRTIO_BLK_DEVICE_FAULTED);
    assert((fp.command & NUS_PCI_COMMAND_BUS_MASTER)==0u);
    assert(resources.queue_memory.physical_address==0x100000u);
    puts("[LULUS] Phase 683 validates guarded activation and fail-closed DMA retention.");
    return 0;
}
