#include "../../src/runtime/os/arch/x86_64/virtio-pci-startup.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define FEATURE_FLUSH (UINT64_C(1) << 9)
typedef struct fake_device {
    uint8_t status;
    uint32_t device_feature_select, driver_feature_select;
    uint32_t device_features[2], driver_features[2];
    uint8_t reject_features_ok, fail_reads, fail_writes;
} fake_device;
static int fake_read(void *context, uint32_t offset, uint8_t width,
                     uint64_t *value) {
    fake_device *d = (fake_device *)context;
    if (d == 0 || value == 0 || d->fail_reads) return -1;
    if (width == 1u && offset == 20u) { *value = d->status; return 0; }
    if (width == 4u && offset == 4u) {
        *value = d->device_features[d->device_feature_select & 1u]; return 0;
    }
    if (width == 4u && offset == 12u) {
        *value = d->driver_features[d->driver_feature_select & 1u]; return 0;
    }
    return -1;
}
static int fake_write(void *context, uint32_t offset, uint8_t width,
                      uint64_t value) {
    fake_device *d = (fake_device *)context;
    if (d == 0 || d->fail_writes) return -1;
    if (width == 1u && offset == 20u) {
        if (value == 0u) d->status = 0u;
        else if (d->reject_features_ok && (value & 0x08u))
            d->status = (uint8_t)(value & (uint8_t)~0x08u);
        else d->status = (uint8_t)value;
        return 0;
    }
    if (width == 4u && offset == 0u) { d->device_feature_select=(uint32_t)value; return 0; }
    if (width == 4u && offset == 8u) { d->driver_feature_select=(uint32_t)value; return 0; }
    if (width == 4u && offset == 12u) {
        d->driver_features[d->driver_feature_select & 1u]=(uint32_t)value; return 0;
    }
    return -1;
}
static void setup(fake_device *d, nus_virtio_pci_common_io *c) {
    memset(d, 0, sizeof(*d));
    d->device_features[0] = (uint32_t)FEATURE_FLUSH;
    c->length=NUS_VIRTIO_PCI_COMMON_MIN_LENGTH;
    c->read=fake_read; c->write=fake_write; c->context=d;
}
int main(void) {
    fake_device d; nus_virtio_pci_common_io c;
    nus_virtio_pci_startup_result r;
    setup(&d,&c);
    assert(nus_virtio_pci_startup_negotiate(&c,1u,4u,FEATURE_FLUSH,FEATURE_FLUSH,&r)==0);
    assert(r.reset_verified==1u && r.driver_handshake_verified==1u && r.features_verified==1u);
    assert(r.accepted_features==FEATURE_FLUSH && (d.status&0x0Bu)==0x0Bu);
    assert((d.status&0x04u)==0u); /* DRIVER_OK must remain clear. */
    setup(&d,&c);
    assert(nus_virtio_pci_startup_negotiate(&c,0u,4u,FEATURE_FLUSH,FEATURE_FLUSH,&r)==-2);
    assert(r.reset_verified==0u);
    setup(&d,&c);
    assert(nus_virtio_pci_startup_negotiate(&c,1u,4u,0u,FEATURE_FLUSH,&r)==-5);
    assert(r.reset_verified==0u);
    setup(&d,&c);
    assert(nus_virtio_pci_startup_negotiate(&c,1u,4u,(FEATURE_FLUSH | (FEATURE_FLUSH<<1)),FEATURE_FLUSH<<1,&r)==-30);
    assert(r.reset_verified==1u && r.driver_handshake_verified==1u && r.features_verified==0u);
    setup(&d,&c); d.reject_features_ok=1u;
    assert(nus_virtio_pci_startup_negotiate(&c,1u,4u,FEATURE_FLUSH,FEATURE_FLUSH,&r)==-30);
    assert(r.driver_handshake_verified==1u && r.features_verified==0u);
    setup(&d,&c); d.fail_writes=1u;
    assert(nus_virtio_pci_startup_negotiate(&c,1u,4u,FEATURE_FLUSH,FEATURE_FLUSH,&r)==-10);
    puts("Phase 579 VirtIO PCI startup sequence: PASS");
    return 0;
}
