#include "../../src/runtime/os/arch/x86_64/virtio-pci-reset.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct fake { uint8_t status; uint32_t reset_reads; uint32_t reset_delay; int reject_ack; int reject_driver; int fail_write; } fake;
static int rd(void *p,uint32_t o,uint8_t w,uint64_t *v) {
 fake *f=p;if(!f||!v||o!=20u||w!=1u)return -1;
 if(f->status==UINT8_MAX && f->reset_reads>=f->reset_delay)f->status=0u;
 else if(f->status==UINT8_MAX)f->reset_reads++;
 *v=f->status;return 0;
}
static int wr(void *p,uint32_t o,uint8_t w,uint64_t v) {
 fake *f=p;if(!f||o!=20u||w!=1u||f->fail_write)return -1;
 f->status=(uint8_t)v;
 if(v==0u){f->status=UINT8_MAX;f->reset_reads=0u;}
 if(f->reject_ack && f->status==NUS_VIRTIO_STATUS_ACKNOWLEDGE)f->status=0u;
 if(f->reject_driver && f->status==(NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER))f->status=NUS_VIRTIO_STATUS_ACKNOWLEDGE;
 return 0;
}
static void setup(fake *f,nus_virtio_pci_common_io *c) {
 memset(f,0,sizeof(*f));c->length=NUS_VIRTIO_PCI_COMMON_MIN_LENGTH;c->read=rd;c->write=wr;c->context=f;
}
int main(void) {
 fake f;nus_virtio_pci_common_io c;uint8_t status=0;
 setup(&f,&c);f.status=UINT8_MAX;f.reset_delay=2;
 assert(nus_virtio_pci_reset_device(&c,3u,&status)==0&&status==0u);
 assert(nus_virtio_pci_begin_driver(&c,&status)==0);
 assert(status==(NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER));
 setup(&f,&c);f.status=UINT8_MAX;f.reset_delay=4;
 assert(nus_virtio_pci_reset_device(&c,2u,&status)==-6);
 setup(&f,&c);f.status=NUS_VIRTIO_STATUS_DRIVER;
 assert(nus_virtio_pci_begin_driver(&c,&status)==-4);
 setup(&f,&c);f.reject_ack=1;
 assert(nus_virtio_pci_begin_driver(&c,&status)==-7);
 setup(&f,&c);f.reject_driver=1;
 assert(nus_virtio_pci_begin_driver(&c,&status)==-10);
 setup(&f,&c);f.fail_write=1;
 assert(nus_virtio_pci_reset_device(&c,2u,&status)==-4);
 setup(&f,&c);f.status=0u;
 assert(nus_virtio_pci_reset_device(&c,0u,&status)==-3);
 puts("Phase 578 VirtIO reset and driver handshake: PASS");return 0;
}
