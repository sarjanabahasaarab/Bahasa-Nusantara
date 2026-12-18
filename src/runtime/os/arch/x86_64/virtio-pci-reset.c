#include "virtio-pci-reset.h"
#define V_DEVICE_STATUS 20u
static int read_status(const nus_virtio_pci_common_io *c,uint8_t *status) {
 uint64_t raw=0;
 if(!c||!status||!c->read||c->length<NUS_VIRTIO_PCI_COMMON_MIN_LENGTH) return -1;
 if(c->read(c->context,V_DEVICE_STATUS,1u,&raw)!=0||raw>UINT8_MAX) return -2;
 *status=(uint8_t)raw; return 0;
}
static int write_status(const nus_virtio_pci_common_io *c,uint8_t status) {
 if(!c||!c->write||c->length<NUS_VIRTIO_PCI_COMMON_MIN_LENGTH) return -1;
 return c->write(c->context,V_DEVICE_STATUS,1u,status)==0?0:-2;
}
int nus_virtio_pci_reset_device(const nus_virtio_pci_common_io *common,
 uint32_t poll_limit,uint8_t *verified_status) {
 uint32_t i; uint8_t status=UINT8_MAX;
 if(!verified_status) return -1;
 *verified_status=UINT8_MAX;
 if(!common||common->length<NUS_VIRTIO_PCI_COMMON_MIN_LENGTH||
    !common->read||!common->write) return -2;
 if(poll_limit==0u) return -3;
 if(write_status(common,0u)!=0) return -4;
 for(i=0;i<poll_limit;i++) {
  if(read_status(common,&status)!=0) return -5;
  if(status==0u) { *verified_status=0u; return 0; }
 }
 return -6;
}
int nus_virtio_pci_begin_driver(const nus_virtio_pci_common_io *common,
 uint8_t *verified_status) {
 uint8_t status=UINT8_MAX;
 if(!verified_status) return -1;
 *verified_status=UINT8_MAX;
 if(!common||common->length<NUS_VIRTIO_PCI_COMMON_MIN_LENGTH||
    !common->read||!common->write) return -2;
 if(read_status(common,&status)!=0) return -3;
 if(status!=0u) return -4;
 if(write_status(common,NUS_VIRTIO_STATUS_ACKNOWLEDGE)!=0) return -5;
 if(read_status(common,&status)!=0) return -6;
 if(status!=NUS_VIRTIO_STATUS_ACKNOWLEDGE) return -7;
 if(write_status(common,(uint8_t)(NUS_VIRTIO_STATUS_ACKNOWLEDGE|
                                  NUS_VIRTIO_STATUS_DRIVER))!=0) return -8;
 if(read_status(common,&status)!=0) return -9;
 if(status!=(uint8_t)(NUS_VIRTIO_STATUS_ACKNOWLEDGE|
                      NUS_VIRTIO_STATUS_DRIVER)) return -10;
 *verified_status=status; return 0;
}
