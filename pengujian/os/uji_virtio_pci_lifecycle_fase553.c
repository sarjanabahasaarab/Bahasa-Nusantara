#include "../../src/runtime/os/arch/x86_64/virtio-pci-lifecycle.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct fake { uint64_t r[56]; int reject_ok; int fail_write; } fake;
static int read_reg(void *p,uint32_t o,uint8_t w,uint64_t *v){
 fake *f=p;if(!f||!v||o+w>56u||(w!=1u&&w!=2u&&w!=8u))return -1;*v=f->r[o];return 0;
}
static int write_reg(void *p,uint32_t o,uint8_t w,uint64_t v){
 fake *f=p;if(!f||o+w>56u||(w!=1u&&w!=2u&&w!=8u)||f->fail_write)return -1;
 f->r[o]=v;if(o==20u&&f->reject_ok)f->r[o]&=(uint8_t)~NUS_VIRTIO_STATUS_DRIVER_OK;return 0;
}
static void init(fake *f,nus_virtio_pci_common_io *c){
 memset(f,0,sizeof(*f));f->r[18]=1;f->r[20]=NUS_VIRTIO_STATUS_ACKNOWLEDGE|
 NUS_VIRTIO_STATUS_DRIVER|NUS_VIRTIO_STATUS_FEATURES_OK;f->r[24]=64;f->r[28]=1;
 f->r[32]=UINT64_C(0x100000);f->r[40]=UINT64_C(0x101000);f->r[48]=UINT64_C(0x102000);
 c->length=NUS_VIRTIO_PCI_COMMON_MIN_LENGTH;c->read=read_reg;c->write=write_reg;c->context=f;
}
static void ready(nus_virtio_pci_driver_ready *r){memset(r,1,sizeof(*r));r->configured_queue_count=1;}
int main(void){
 fake f;nus_virtio_pci_common_io c;nus_virtio_pci_driver_ready r;uint8_t s=0;
 init(&f,&c);ready(&r);assert(nus_virtio_pci_set_driver_ok(&c,&r,&s)==0);
 assert((s&NUS_VIRTIO_STATUS_DRIVER_OK)!=0);
 init(&f,&c);ready(&r);f.r[28]=0;assert(nus_virtio_pci_set_driver_ok(&c,&r,&s)==-4);
 assert((f.r[20]&NUS_VIRTIO_STATUS_DRIVER_OK)==0);
 init(&f,&c);ready(&r);f.r[40]=0;assert(nus_virtio_pci_set_driver_ok(&c,&r,&s)==-4);
 init(&f,&c);ready(&r);f.r[18]=0;assert(nus_virtio_pci_set_driver_ok(&c,&r,&s)==-4);
 init(&f,&c);ready(&r);r.configured_queue_count=2;assert(nus_virtio_pci_set_driver_ok(&c,&r,&s)==-4);
 init(&f,&c);ready(&r);f.r[20]=NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER;
 assert(nus_virtio_pci_set_driver_ok(&c,&r,&s)==-6);
 init(&f,&c);ready(&r);f.reject_ok=1;assert(nus_virtio_pci_set_driver_ok(&c,&r,&s)==-9);
 init(&f,&c);ready(&r);f.fail_write=1;assert(nus_virtio_pci_set_driver_ok(&c,&r,&s)==-4);
 puts("Phase 553 DRIVER_OK queue-state verification: PASS");return 0;
}
