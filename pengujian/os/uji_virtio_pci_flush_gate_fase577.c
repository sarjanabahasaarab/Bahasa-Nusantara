#include "../../src/runtime/os/arch/x86_64/virtio-pci-features.h"
#define NUS_VIRTIO_BLK_F_FLUSH 9u
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct fake {
 uint32_t device_select,driver_select,device[2],driver[2];
 uint8_t status;
 int reject_features_ok;
} fake;
static int rd(void *p,uint32_t o,uint8_t w,uint64_t *v) {
 fake *f=p; if(!f||!v)return -1;
 if(o==20u&&w==1u){*v=f->status;return 0;}
 if(o==4u&&w==4u){*v=f->device[f->device_select&1u];return 0;}
 if(o==12u&&w==4u){*v=f->driver[f->driver_select&1u];return 0;}
 return -1;
}
static int wr(void *p,uint32_t o,uint8_t w,uint64_t v) {
 fake *f=p;if(!f)return -1;
 if(o==0u&&w==4u){f->device_select=(uint32_t)v;return 0;}
 if(o==8u&&w==4u){f->driver_select=(uint32_t)v;return 0;}
 if(o==12u&&w==4u){f->driver[f->driver_select&1u]=(uint32_t)v;return 0;}
 if(o==20u&&w==1u){f->status=(uint8_t)v;if(f->reject_features_ok)f->status&=(uint8_t)~NUS_VIRTIO_STATUS_FEATURES_OK;return 0;}
 return -1;
}
int main(void) {
 fake f; nus_virtio_pci_common_io c; uint64_t accepted=0;
 const uint64_t mask=UINT64_C(1)<<NUS_VIRTIO_BLK_F_FLUSH;
 memset(&f,0,sizeof(f));f.device[0]=(uint32_t)mask;
 f.status=NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER;
 c.length=NUS_VIRTIO_PCI_COMMON_MIN_LENGTH;c.read=rd;c.write=wr;c.context=&f;
 assert(nus_virtio_pci_negotiate_features(&c,mask,mask,&accepted)==0);
 assert(accepted==mask);
 assert(nus_virtio_pci_has_negotiated_feature(&c,NUS_VIRTIO_BLK_F_FLUSH)==0);
 f.status|=NUS_VIRTIO_STATUS_DRIVER_OK;
 assert(nus_virtio_pci_has_negotiated_feature(&c,NUS_VIRTIO_BLK_F_FLUSH)==1);
 f.driver[0]=0u;
 assert(nus_virtio_pci_has_negotiated_feature(&c,NUS_VIRTIO_BLK_F_FLUSH)==0);
 f.driver[0]=(uint32_t)mask;
 f.status|=NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET;
 assert(nus_virtio_pci_has_negotiated_feature(&c,NUS_VIRTIO_BLK_F_FLUSH)==0);
 f.status&=(uint8_t)~NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET;
 f.status|=NUS_VIRTIO_STATUS_FAILED;
 assert(nus_virtio_pci_has_negotiated_feature(&c,NUS_VIRTIO_BLK_F_FLUSH)==0);
 f.status=NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER;
 f.reject_features_ok=1;accepted=UINT64_MAX;
 assert(nus_virtio_pci_negotiate_features(&c,mask,mask,&accepted)==-12);
 assert(accepted==0u);
 puts("Phase 577 live VirtIO FLUSH feature gate: PASS");return 0;
}
