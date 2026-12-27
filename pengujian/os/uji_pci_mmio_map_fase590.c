#include "../../src/runtime/os/arch/x86_64/pci-mmio-map.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
typedef struct fake_mapper { int reserve_result,map_result,unmap_result,release_result; unsigned int reserves,maps,unmaps,releases; uint64_t next_virtual; uint64_t token; uint64_t last_released_token; uint8_t last_cache_policy; } fake_mapper;
static int reserve(void*c,uint64_t s,uint64_t a,uint64_t*v){fake_mapper*f=c;assert(s==0x2000u);assert(a==4096u);++f->reserves;*v=f->next_virtual;return f->reserve_result;}
static int map_range(void*c,uint64_t v,uint64_t p,uint64_t s,uint8_t cache){fake_mapper*f=c;assert(v==f->next_virtual);assert(p==UINT64_C(0xFEBF0000));assert(s==0x2000u);++f->maps;f->last_cache_policy=cache;return f->map_result;}
static int unmap_range(void*c,uint64_t v,uint64_t s){fake_mapper*f=c;assert(v==f->next_virtual);assert(s==0x2000u);++f->unmaps;return f->unmap_result;}
static int release_range(void*c,uint64_t v,uint64_t s){fake_mapper*f=c;assert(v==f->next_virtual);assert(s==0x2000u);++f->releases;return f->release_result;}
static int reserve_owned(void*c,uint64_t s,uint64_t a,uint64_t*v,uint64_t*t){fake_mapper*f=c;int r=reserve(c,s,a,v);*t=f->token;return r;}
static int release_owned(void*c,uint64_t v,uint64_t s,uint64_t t){fake_mapper*f=c;f->last_released_token=t;if(t!=f->token)return -1;return release_range(c,v,s);}
static nus_pci_mmio_mapping_ops operations(fake_mapper*f){nus_pci_mmio_mapping_ops o={f,reserve,map_range,unmap_range,release_range,0,0};return o;}
static nus_pci_mmio_range physical_range(void){nus_pci_mmio_range r={UINT64_C(0xFEBF0000),0x2000u,UINT64_C(0xFEBF1FFF),32u};return r;}
static int create_fresh(const nus_pci_mmio_mapping_ops*o,const nus_pci_mmio_range*r,nus_pci_mmio_mapping*m){nus_pci_mmio_mapping_init(m);return nus_pci_mmio_mapping_create(o,r,m);}
static void init_fake(fake_mapper*f){f->reserve_result=f->map_result=f->unmap_result=f->release_result=0;f->reserves=f->maps=f->unmaps=f->releases=0u;f->next_virtual=UINT64_C(0xFFFF800000100000);f->token=UINT64_C(0xA55A);f->last_released_token=0u;f->last_cache_policy=0u;}
int main(void){
 fake_mapper f;nus_pci_mmio_mapping_ops ops;nus_pci_mmio_range r=physical_range();nus_pci_mmio_mapping m;
 init_fake(&f);ops=operations(&f);assert(create_fresh(&ops,&r,&m)==0);assert(m.state==NUS_PCI_MMIO_MAPPING_ACTIVE);{uint64_t saved=m.virtual_base;assert(nus_pci_mmio_mapping_create(&ops,&r,&m)==-6);assert(m.state==NUS_PCI_MMIO_MAPPING_ACTIVE&&m.virtual_base==saved&&f.unmaps==0u&&f.releases==0u);}assert(f.maps==1u&&f.last_cache_policy==NUS_PCI_MMIO_CACHE_DEVICE);assert(nus_pci_mmio_mapping_destroy(&m)==0);assert(m.state==NUS_PCI_MMIO_MAPPING_EMPTY&&f.unmaps==1u&&f.releases==1u);assert(nus_pci_mmio_mapping_destroy(&m)==0);
 init_fake(&f);f.map_result=-1;ops=operations(&f);assert(create_fresh(&ops,&r,&m)==-3);assert(m.state==NUS_PCI_MMIO_MAPPING_EMPTY&&f.unmaps==1u&&f.releases==1u);
 init_fake(&f);f.map_result=-1;f.unmap_result=-1;ops=operations(&f);assert(create_fresh(&ops,&r,&m)==-4);assert(m.state==NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED);f.unmap_result=0;assert(nus_pci_mmio_mapping_destroy(&m)==0);assert(m.state==NUS_PCI_MMIO_MAPPING_EMPTY&&f.unmaps==2u);
 init_fake(&f);f.map_result=-1;f.release_result=-1;ops=operations(&f);assert(create_fresh(&ops,&r,&m)==-5);assert(m.state==NUS_PCI_MMIO_MAPPING_RESERVED);f.release_result=0;assert(nus_pci_mmio_mapping_destroy(&m)==0);
 init_fake(&f);ops=operations(&f);assert(create_fresh(&ops,&r,&m)==0);f.unmap_result=-1;assert(nus_pci_mmio_mapping_destroy(&m)==-2);assert(m.state==NUS_PCI_MMIO_MAPPING_RECOVERY_REQUIRED);f.unmap_result=0;f.release_result=-1;assert(nus_pci_mmio_mapping_destroy(&m)==-3);assert(m.state==NUS_PCI_MMIO_MAPPING_RESERVED);f.release_result=0;assert(nus_pci_mmio_mapping_destroy(&m)==0);
 init_fake(&f);f.reserve_result=-1;ops=operations(&f);assert(create_fresh(&ops,&r,&m)==-2);assert(m.state==NUS_PCI_MMIO_MAPPING_EMPTY);
 init_fake(&f);f.next_virtual=UINT64_C(0xFFFF800000100001);ops=operations(&f);assert(create_fresh(&ops,&r,&m)==-2);assert(m.state==NUS_PCI_MMIO_MAPPING_EMPTY&&f.releases==1u);
 init_fake(&f);f.next_virtual=0u;ops=operations(&f);assert(create_fresh(&ops,&r,&m)==-2);assert(m.state==NUS_PCI_MMIO_MAPPING_EMPTY&&f.releases==1u);
 r.last_byte++;assert(create_fresh(&ops,&r,&m)==-1);assert(m.state==NUS_PCI_MMIO_MAPPING_EMPTY);
  r.last_byte=physical_range().last_byte;

 /* Ownership-aware release rejects stale tokens even when VA and size match. */
 init_fake(&f);ops=operations(&f);ops.reserve_owned=reserve_owned;ops.release_owned=release_owned;
 assert(create_fresh(&ops,&r,&m)==0);assert(m.reservation_token==f.token);
 m.reservation_token++;
 assert(nus_pci_mmio_mapping_destroy(&m)==-3);assert(m.state==NUS_PCI_MMIO_MAPPING_RESERVED);
 assert(f.last_released_token==f.token+1u);
 m.reservation_token=f.token;
 assert(nus_pci_mmio_mapping_destroy(&m)==0);assert(f.last_released_token==f.token);

 puts("[LULUS] Phase 590/592/653 MMIO transaction rollback, retry and exact ownership");return 0;
}
