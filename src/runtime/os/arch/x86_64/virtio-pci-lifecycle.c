#include "virtio-pci-lifecycle.h"
#include <stdint.h>
#define V_NUM_QUEUES 18u
#define V_DEVICE_STATUS 20u
#define V_QUEUE_SELECT 22u
#define V_QUEUE_SIZE 24u
#define V_QUEUE_ENABLE 28u
#define V_QUEUE_DESC 32u
#define V_QUEUE_AVAIL 40u
#define V_QUEUE_USED 48u
static int rd(const nus_virtio_pci_common_io *c,uint32_t o,uint8_t w,uint64_t *v){
 if(!c||!v||!c->read||o>c->length||(uint32_t)w>c->length-o)return -1;
 return c->read(c->context,o,w,v)==0?0:-2;
}
static int wr(const nus_virtio_pci_common_io *c,uint32_t o,uint8_t w,uint64_t v){
 if(!c||!c->write||o>c->length||(uint32_t)w>c->length-o)return -1;
 return c->write(c->context,o,w,v)==0?0:-2;
}
static int all_ready(const nus_virtio_pci_driver_ready *r){
 return r&&r->device_identified==1u&&r->common_config_mapped==1u&&
 r->features_negotiated==1u&&r->dma_buffers_ready==1u&&r->queues_configured==1u&&
 r->pci_memory_space_enabled==1u&&r->pci_bus_master_enabled==1u&&
 r->completion_path_ready==1u&&r->configured_queue_count!=0u;
}
/* Caller must serialize access to the shared queue_select register. */
static int verify_queues(const nus_virtio_pci_common_io *c,
 const nus_virtio_pci_driver_ready *r){
 uint64_t count=0; uint16_t i;
 if(rd(c,V_NUM_QUEUES,2,&count)||count==0||count>UINT16_MAX||
    r->configured_queue_count>count)return -1;
 for(i=0;i<r->configured_queue_count;i++){
  uint64_t en=0,sz=0,desc=0,avail=0,used=0;
  if(wr(c,V_QUEUE_SELECT,2,i)||rd(c,V_QUEUE_ENABLE,2,&en)||
     rd(c,V_QUEUE_SIZE,2,&sz)||rd(c,V_QUEUE_DESC,8,&desc)||
     rd(c,V_QUEUE_AVAIL,8,&avail)||rd(c,V_QUEUE_USED,8,&used))return -2;
  if(en!=1||sz==0||sz>UINT16_MAX||desc==0||avail==0||used==0||
     (desc&15u)||(avail&1u)||(used&3u))return -3;
 }
 return 0;
}
int nus_virtio_pci_set_driver_ok(const nus_virtio_pci_common_io *common,
 const nus_virtio_pci_driver_ready *ready,uint8_t *verified_status){
 uint64_t raw=0;uint8_t status,after;
 const uint8_t required=(uint8_t)(NUS_VIRTIO_STATUS_ACKNOWLEDGE|
  NUS_VIRTIO_STATUS_DRIVER|NUS_VIRTIO_STATUS_FEATURES_OK);
 const uint8_t forbidden=(uint8_t)(NUS_VIRTIO_STATUS_FAILED|
  NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET|NUS_VIRTIO_STATUS_DRIVER_OK);
 if (!verified_status) return -1;
 *verified_status = 0u;
 if(!common||common->length<NUS_VIRTIO_PCI_COMMON_MIN_LENGTH||
    !common->read||!common->write)return -2;
 if(!all_ready(ready))return -3;
 if(verify_queues(common,ready))return -4;
 if(rd(common,V_DEVICE_STATUS,1,&raw)||raw>UINT8_MAX)return -5;
 status=(uint8_t)raw;
 if((status&required)!=required||(status&forbidden)!=0u)return -6;
 if(wr(common,V_DEVICE_STATUS,1,(uint8_t)(status|NUS_VIRTIO_STATUS_DRIVER_OK)))return -7;
 if(rd(common,V_DEVICE_STATUS,1,&raw)||raw>UINT8_MAX)return -8;
 after=(uint8_t)raw;*verified_status=after;
 if((after&NUS_VIRTIO_STATUS_DRIVER_OK)==0u||
    (after&(NUS_VIRTIO_STATUS_FAILED|NUS_VIRTIO_STATUS_DEVICE_NEEDS_RESET))!=0u)return -9;
 return 0;
}
