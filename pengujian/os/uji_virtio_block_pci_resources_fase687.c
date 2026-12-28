/* SPDX-License-Identifier: Apache-2.0 */
#include "virtio-block-pci-resources.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

typedef struct {
    uint32_t config[64], masks[6], address;
    uint8_t probing[6];
    unsigned lock_depth, writes;
} fake_pci;
static uint32_t in32(void *p,uint16_t port) {
    fake_pci *f=p; uint16_t o=(uint16_t)(f->address&0xFCu);
    assert(port==NUS_PCI_CONFIG_DATA_PORT);
    if(o>=0x10u&&o<=0x24u) { unsigned b=(o-0x10u)/4u; if(f->probing[b]) return f->masks[b]; }
    return f->config[o/4u];
}
static void out32(void *p,uint16_t port,uint32_t v) {
    fake_pci *f=p; uint16_t o;
    if(port==NUS_PCI_CONFIG_ADDRESS_PORT){f->address=v;return;}
    assert(port==NUS_PCI_CONFIG_DATA_PORT); o=(uint16_t)(f->address&0xFCu); ++f->writes;
    if(o>=0x10u&&o<=0x24u){unsigned b=(o-0x10u)/4u;if(v==UINT32_MAX){assert((f->config[1]&7u)==0u);f->probing[b]=1u;}else{f->config[o/4u]=v;f->probing[b]=0u;}}
    else f->config[o/4u]=v;
}
static uint16_t in16(void *p,uint16_t port){fake_pci*f=p;assert(port==NUS_PCI_CONFIG_DATA_PORT);return(uint16_t)f->config[(f->address&0xFCu)/4u];}
static void out16(void *p,uint16_t port,uint16_t v){fake_pci*f=p;uint16_t o=(uint16_t)(f->address&0xFCu);assert(port==NUS_PCI_CONFIG_DATA_PORT);f->config[o/4u]=(f->config[o/4u]&UINT32_C(0xFFFF0000))|v;}
static void lock(void*p){fake_pci*f=p;assert(f->lock_depth==0u);f->lock_depth=1u;}
static void unlock(void*p){fake_pci*f=p;assert(f->lock_depth==1u);f->lock_depth=0u;}
static void setup(fake_pci*f,nus_pci_cf8cfc*pci,nus_pci_io16*io16){
    nus_pci_io io;
    *f=(fake_pci){0};
    f->config[0]=(uint32_t)NUS_VIRTIO_PCI_VENDOR_ID|((uint32_t)NUS_VIRTIO_BLK_PCI_DEVICE_ID<<16);
    f->config[1]=NUS_PCI_COMMAND_IO_SPACE|NUS_PCI_COMMAND_MEMORY_SPACE|NUS_PCI_COMMAND_BUS_MASTER;
    f->config[4]=UINT32_C(0xFEBF0000); /* BAR0: 8 KiB MMIO */
    f->config[6]=UINT32_C(0x34500004); /* BAR2: 64-bit MMIO */
    f->config[7]=UINT32_C(0x00000012);
    f->masks[0]=UINT32_C(0xFFFFE000);
    f->masks[2]=UINT32_C(0xFFFFC004);
    f->masks[3]=UINT32_MAX;
    io=(nus_pci_io){f,in32,out32,lock,unlock};
    *io16=(nus_pci_io16){f,in16,out16};
    assert(nus_pci_cf8cfc_init(pci,&io,0u,0u)==0);
}
static nus_virtio_blk_pci_candidate candidate(void){
    nus_virtio_blk_pci_candidate c={0};
    c.bus=0u;c.device=2u;c.function=0u;c.header_type=0u;
    c.capabilities.vendor_id=NUS_VIRTIO_PCI_VENDOR_ID;
    c.capabilities.device_id=NUS_VIRTIO_BLK_PCI_DEVICE_ID;
    c.capabilities.count=3u;
    c.capabilities.entries[0]=(nus_virtio_pci_capability){NUS_VIRTIO_PCI_CAP_COMMON,0u,0x100u,56u,0u,0u};
    c.capabilities.entries[1]=(nus_virtio_pci_capability){NUS_VIRTIO_PCI_CAP_DEVICE,0u,0x200u,8u,0u,0u};
    c.capabilities.entries[2]=(nus_virtio_pci_capability){NUS_VIRTIO_PCI_CAP_NOTIFY,2u,0x100u,2u,4u,1u};
    return c;
}
int main(void){
    fake_pci f; nus_pci_cf8cfc pci; nus_pci_io16 io16;
    nus_virtio_blk_pci_candidate c=candidate();
    nus_virtio_blk_pci_resources_report report;
    setup(&f,&pci,&io16);
    assert(nus_virtio_blk_pci_probe_resources(&pci,&io16,&c,0u,&report)==NUS_VIRTIO_BLK_PCI_RESOURCES_NOT_QUIESCED);
    assert(f.writes==0u);
    assert(nus_virtio_blk_pci_probe_resources(&pci,&io16,&c,1u,&report)==NUS_VIRTIO_BLK_PCI_RESOURCES_OK);
    assert(report.validated==1u && report.bus_master_left_disabled==1u);
    assert(report.referenced_bar_mask==((1u<<0)|(1u<<2)));
    assert(report.trusted_bar_sizes[0]==0x2000u && report.trusted_bar_sizes[2]==0x4000u);
    assert(f.config[4]==UINT32_C(0xFEBF0000) && f.config[6]==UINT32_C(0x34500004) && f.config[7]==UINT32_C(0x12));
    assert((f.config[1]&NUS_PCI_COMMAND_BUS_MASTER)==0u && f.lock_depth==0u);

    setup(&f,&pci,&io16); c=candidate(); c.capabilities.entries[2].offset=0x4000u;
    assert(nus_virtio_blk_pci_probe_resources(&pci,&io16,&c,1u,&report)==NUS_VIRTIO_BLK_PCI_RESOURCES_CAPABILITY_RANGE);
    assert(f.config[6]==UINT32_C(0x34500004) && (f.config[1]&NUS_PCI_COMMAND_BUS_MASTER)==0u);

    setup(&f,&pci,&io16); c=candidate(); c.capabilities.entries[2].bar=1u;
    assert(nus_virtio_blk_pci_probe_resources(&pci,&io16,&c,1u,&report)==NUS_VIRTIO_BLK_PCI_RESOURCES_BAR_LAYOUT);
    assert(f.lock_depth==0u);
    puts("[LULUS] Phase 687 VirtIO BAR resource sizing, capability bounds and Bus Master safety.");
    return 0;
}
