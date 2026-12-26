#include "pci-mmio-map.h"
static void clear_mapping(nus_pci_mmio_mapping *m) {
    m->ops.context=0;
    m->ops.reserve=0; m->ops.map=0; m->ops.unmap=0; m->ops.release=0;
    m->ops.reserve_owned=0; m->ops.release_owned=0;
    m->virtual_base=0u; m->reservation_token=0u; m->physical.base=0u; m->physical.size=0u;
    m->physical.last_byte=0u; m->physical.physical_address_bits=0u;
    m->state=NUS_PCI_MMIO_MAPPING_EMPTY;
}
void nus_pci_mmio_mapping_init(nus_pci_mmio_mapping *m) {
    if(m!=0) clear_mapping(m);
}
static int valid_physical_range(const nus_pci_mmio_range *r) {
    uint64_t last;
    if(r==0||r->base==0u||r->size==0u||r->physical_address_bits==0u||
       r->physical_address_bits>64u) return 0;
    if((r->base&4095u)!=0u||(r->size&4095u)!=0u||
       r->size-1u>UINT64_MAX-r->base) return 0;
    last=r->base+r->size-1u;
    if(last!=r->last_byte) return 0;
    if(r->physical_address_bits<64u&&
       last>((UINT64_C(1)<<r->physical_address_bits)-1u)) return 0;
    return 1;
}
static int reserve_mapping(const nus_pci_mmio_mapping_ops *ops,
                           uint64_t size, uint64_t *va, uint64_t *token)
{
    if (ops->reserve_owned != 0 || ops->release_owned != 0) {
        if (ops->reserve_owned == 0 || ops->release_owned == 0)
            return -1;
        *token = 0u;
        return ops->reserve_owned(ops->context, size, 4096u, va, token);
    }
    if (ops->reserve == 0 || ops->release == 0) return -1;
    *token = 0u;
    return ops->reserve(ops->context, size, 4096u, va);
}
static int release_mapping(const nus_pci_mmio_mapping *m)
{
    if (m->ops.reserve_owned != 0 && m->ops.release_owned != 0)
        return m->ops.release_owned(m->ops.context, m->virtual_base,
                                    m->physical.size, m->reservation_token);
    if (m->ops.release == 0) return -1;
    return m->ops.release(m->ops.context, m->virtual_base, m->physical.size);
}
int nus_pci_mmio_mapping_create(const nus_pci_mmio_mapping_ops *ops,
    const nus_pci_mmio_range *physical,nus_pci_mmio_mapping *m) {
    uint64_t va=0u;
    uint64_t token=0u;
    if(m==0) return -1;
    /* Caller must initialize fresh storage; never erase a live transaction. */
    if(m->state!=NUS_PCI_MMIO_MAPPING_EMPTY) return -6;
    if(ops==0||physical==0||ops->map==0||ops->unmap==0||
       ((ops->reserve_owned==0)!=(ops->release_owned==0))||
       ((ops->reserve_owned==0)&&(ops->reserve==0||ops->release==0))||
       !valid_physical_range(physical)) return -1;
    m->ops=*ops; m->physical=*physical;
    if(reserve_mapping(ops,physical->size,&va,&token)!=0) return -2;
    m->virtual_base=va; m->reservation_token=token;
    m->state=NUS_PCI_MMIO_MAPPING_RESERVED;
    if(va==0u||(va&4095u)!=0u) {
        if(release_mapping(m)!=0) return -4;
        clear_mapping(m); return -2;
    }
    if(ops->map(ops->context,va,physical->base,physical->size,
                NUS_PCI_MMIO_CACHE_DEVICE)!=0) {
        m->state=NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED;
        if(ops->unmap(ops->context,va,physical->size)!=0) return -4;
        m->state=NUS_PCI_MMIO_MAPPING_RESERVED;
        if(release_mapping(m)!=0) return -5;
        clear_mapping(m); return -3;
    }
    m->state=NUS_PCI_MMIO_MAPPING_ACTIVE; return 0;
}
int nus_pci_mmio_mapping_destroy(nus_pci_mmio_mapping *m) {
    if(m==0) return -1;
    if(m->state==NUS_PCI_MMIO_MAPPING_EMPTY) return 0;
    if(m->state==NUS_PCI_MMIO_MAPPING_ACTIVE||
       m->state==NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED) {
        if(m->ops.unmap(m->ops.context,m->virtual_base,m->physical.size)!=0) {
            m->state=NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED; return -2;
        }
        m->state=NUS_PCI_MMIO_MAPPING_RESERVED;
    }
    if(m->state!=NUS_PCI_MMIO_MAPPING_RESERVED) return -1;
    if(release_mapping(m)!=0) return -3;
    clear_mapping(m); return 0;
}
