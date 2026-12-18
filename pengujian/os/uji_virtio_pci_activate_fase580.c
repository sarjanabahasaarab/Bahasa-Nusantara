#include "../../src/runtime/os/arch/x86_64/virtio-pci-activate.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct fake {
    uint8_t status;
    uint16_t queue_select, queue_max, queue_size, queue_enable, num_queues;
    uint16_t notify_offset;
    uint64_t desc, avail, used;
    uint32_t queue_enable_writes;
} fake;
static int rd(void *ctx, uint32_t off, uint8_t width, uint64_t *v) {
    fake *f=(fake *)ctx;
    if(!f||!v)return -1;
    if(off==18u&&width==2u)*v=f->num_queues;
    else if(off==20u&&width==1u)*v=f->status;
    else if(off==22u&&width==2u)*v=f->queue_select;
    else if(off==24u&&width==2u)*v=f->queue_size?f->queue_size:f->queue_max;
    else if(off==28u&&width==2u)*v=f->queue_enable;
    else if(off==30u&&width==2u)*v=f->notify_offset;
    else if(off==32u&&width==8u)*v=f->desc;
    else if(off==40u&&width==8u)*v=f->avail;
    else if(off==48u&&width==8u)*v=f->used;
    else return -1;
    return 0;
}
static int wr(void *ctx,uint32_t off,uint8_t width,uint64_t v) {
    fake *f=(fake *)ctx;
    if(!f)return -1;
    if(off==20u&&width==1u)f->status=(uint8_t)v;
    else if(off==22u&&width==2u)f->queue_select=(uint16_t)v;
    else if(off==24u&&width==2u)f->queue_size=(uint16_t)v;
    else if(off==28u&&width==2u){f->queue_enable=(uint16_t)v;if(v)f->queue_enable_writes++;}
    else if(off==32u&&width==8u)f->desc=v;
    else if(off==40u&&width==8u)f->avail=v;
    else if(off==48u&&width==8u)f->used=v;
    else return -1;
    return 0;
}
static void setup(fake *f,nus_virtio_pci_common_io *c,
                  nus_virtio_pci_activation_prerequisites *p) {
    memset(f,0,sizeof(*f));f->status=0x0Bu;f->num_queues=1u;
    f->queue_max=8u;f->notify_offset=3u;
    c->length=NUS_VIRTIO_PCI_COMMON_MIN_LENGTH;c->read=rd;c->write=wr;c->context=f;
    p->device_identified=1u;p->common_config_mapped=1u;
    p->features_negotiated=1u;p->dma_buffers_ready=1u;
    p->pci_memory_space_enabled=1u;p->pci_bus_master_enabled=1u;
    p->completion_path_ready=1u;
}
int main(void) {
    fake f;nus_virtio_pci_common_io c;
    nus_virtio_pci_activation_prerequisites p;
    nus_virtio_pci_queue_config q;uint8_t status=0u;
    setup(&f,&c,&p);
    assert(nus_virtio_pci_activate_queue_zero(&c,&p,8u,
        0x1000u,0x2000u,0x3000u,&q,&status)==0);
    assert(q.queue_index==0u&&q.queue_size==8u&&q.notify_offset==3u);
    assert(f.queue_enable==1u&&f.queue_enable_writes==1u);
    assert((status&0x0Fu)==0x0Fu);
    setup(&f,&c,&p);p.pci_bus_master_enabled=0u;
    assert(nus_virtio_pci_activate_queue_zero(&c,&p,8u,
        0x1000u,0x2000u,0x3000u,&q,&status)==-3);
    assert(f.queue_enable_writes==0u&&(f.status&0x04u)==0u);
    setup(&f,&c,&p);
    assert(nus_virtio_pci_activate_queue_zero(&c,&p,8u,
        0x1001u,0x2000u,0x3000u,&q,&status)==-14);
    assert(f.queue_enable_writes==0u&&(f.status&0x04u)==0u);
    setup(&f,&c,&p);f.status=0x03u;
    assert(nus_virtio_pci_activate_queue_zero(&c,&p,8u,
        0x1000u,0x2000u,0x3000u,&q,&status)==-36);
    assert(f.queue_enable==1u&&(f.status&0x04u)==0u);
    puts("Phase 580 VirtIO PCI queue activation: PASS");
    return 0;
}
