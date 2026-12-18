#include "virtio-pci-features.h"
#include <stdint.h>
#define VIRTIO_COMMON_DEVICE_FEATURE_SELECT 0u
#define VIRTIO_COMMON_DEVICE_FEATURE 4u
#define VIRTIO_COMMON_DRIVER_FEATURE_SELECT 8u
#define VIRTIO_COMMON_DRIVER_FEATURE 12u
#define VIRTIO_COMMON_DEVICE_STATUS 20u
static int read32(const nus_virtio_pci_common_io *c,uint32_t o,uint32_t *v) {
 uint64_t r=0;
 if(!v||!c||!c->read||o>c->length||4u>c->length-o||(o&3u)) return -1;
 if(c->read(c->context,o,4u,&r)||r>UINT32_MAX) return -2;
 *v=(uint32_t)r; return 0;
}
static int write32(const nus_virtio_pci_common_io *c,uint32_t o,uint32_t v) {
 if(!c||!c->write||o>c->length||4u>c->length-o||(o&3u)) return -1;
 return c->write(c->context,o,4u,v)?-2:0;
}
static int read8(const nus_virtio_pci_common_io *c,uint32_t o,uint8_t *v) {
 uint64_t r=0;
 if(!v||!c||!c->read||o>=c->length) return -1;
 if(c->read(c->context,o,1u,&r)||r>UINT8_MAX) return -2;
 *v=(uint8_t)r; return 0;
}
static int write8(const nus_virtio_pci_common_io *c,uint32_t o,uint8_t v) {
 if(!c||!c->write||o>=c->length) return -1;
 return c->write(c->context,o,1u,v)?-2:0;
}
static int read_device_features(const nus_virtio_pci_common_io *c,uint64_t *f) {
 uint32_t lo=0,hi=0;
 if(write32(c,VIRTIO_COMMON_DEVICE_FEATURE_SELECT,0u)||
    read32(c,VIRTIO_COMMON_DEVICE_FEATURE,&lo)||
    write32(c,VIRTIO_COMMON_DEVICE_FEATURE_SELECT,1u)||
    read32(c,VIRTIO_COMMON_DEVICE_FEATURE,&hi)) return -1;
 *f=((uint64_t)hi<<32)|lo; return 0;
}
int nus_virtio_pci_negotiate_features(const nus_virtio_pci_common_io *c,
 uint64_t driver,uint64_t required,uint64_t *accepted) {
 uint64_t device=0; uint8_t status=0,verified=0;
 if(!accepted) return -1;
 *accepted=0;
 if(!c||c->length<NUS_VIRTIO_PCI_COMMON_MIN_LENGTH||!c->read||!c->write) return -2;
 if(required&~driver) return -3;
 if(read8(c,VIRTIO_COMMON_DEVICE_STATUS,&status)) return -4;
 if((status&(NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER))!=
    (NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER)||
    (status&(NUS_VIRTIO_STATUS_FAILED|NUS_VIRTIO_STATUS_FEATURES_OK|
             NUS_VIRTIO_STATUS_DRIVER_OK))) return -5;
 if(read_device_features(c,&device)) return -6;
 if(driver&~device) return -7;
 if(required&~device) return -8;
 if(write32(c,VIRTIO_COMMON_DRIVER_FEATURE_SELECT,0u)||
    write32(c,VIRTIO_COMMON_DRIVER_FEATURE,(uint32_t)driver)||
    write32(c,VIRTIO_COMMON_DRIVER_FEATURE_SELECT,1u)||
    write32(c,VIRTIO_COMMON_DRIVER_FEATURE,(uint32_t)(driver>>32))) return -9;
 if(write8(c,VIRTIO_COMMON_DEVICE_STATUS,
           (uint8_t)(status|NUS_VIRTIO_STATUS_FEATURES_OK))) return -10;
 if(read8(c,VIRTIO_COMMON_DEVICE_STATUS,&verified)) return -11;
 if(!(verified&NUS_VIRTIO_STATUS_FEATURES_OK)) {
  (void)write8(c,VIRTIO_COMMON_DEVICE_STATUS,
               (uint8_t)(verified|NUS_VIRTIO_STATUS_FAILED));
  return -12;
 }
 *accepted=driver; return 0;
}
int nus_virtio_pci_has_negotiated_feature(const nus_virtio_pci_common_io *c,
 uint8_t feature_bit) {
 uint8_t status=0;
 uint32_t word=0,page=(uint32_t)feature_bit/32u,bit=(uint32_t)feature_bit%32u;
 if(!c||c->length<NUS_VIRTIO_PCI_COMMON_MIN_LENGTH||!c->read||!c->write) return -1;
 if(read8(c,VIRTIO_COMMON_DEVICE_STATUS,&status)) return -2;
 if((status&(NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER|
             NUS_VIRTIO_STATUS_FEATURES_OK|NUS_VIRTIO_STATUS_DRIVER_OK))!=
    (NUS_VIRTIO_STATUS_ACKNOWLEDGE|NUS_VIRTIO_STATUS_DRIVER|
     NUS_VIRTIO_STATUS_FEATURES_OK|NUS_VIRTIO_STATUS_DRIVER_OK)||
    (status&(NUS_VIRTIO_STATUS_FAILED|NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET))) return 0;
 if(write32(c,VIRTIO_COMMON_DRIVER_FEATURE_SELECT,page)||
    read32(c,VIRTIO_COMMON_DRIVER_FEATURE,&word)) return -3;
 return (word&(UINT32_C(1)<<bit))?1:0;
}
