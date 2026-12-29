/* SPDX-License-Identifier: Apache-2.0 */
#include "native-address-space-root.h"
static int valid_root(uint64_t p,uint8_t b) {
 return p!=0u && b>=12u && b<=52u && (p&4095u)==0u &&
  (p&~NUS_X86_64_PTE_ADDRESS_MASK)==0u && (b==52u || (p>>b)==0u);
}
static int release_pending(nus_x86_64_native_root_manager *m) {
 if(m->pending_release_root==0u)return 0;
 if(m->ops->release_table(m->ops->context,m->pending_release_root)!=0)return -1;
 m->pending_release_root=0u;return 0;
}
int nus_x86_64_native_root_manager_init(nus_x86_64_native_root_manager *m,
 const nus_x86_64_page_table_ops *o,uint64_t template_root,uint8_t bits) {
 if(m==0||o==0||o->table_pointer==0||o->allocate_table==0||o->release_table==0||
  !valid_root(template_root,bits)||o->invalidate_page_sync==0||
  ((o->acquire_mutation_guard==0)!=(o->release_mutation_guard==0)))return -1;
 m->ops=o;m->kernel_template_pml4=template_root;m->active_root=0u;m->active_id=0u;
 m->pending_release_root=0u;m->physical_address_bits=bits;m->initialized=1u;return 0;
}
int nus_x86_64_native_root_create(void *ctx,uint64_t id,uint64_t *out) {
 nus_x86_64_native_root_manager *m=ctx;uint64_t *src=0,*dst=0,root=0;unsigned i;
 if(m==0||m->initialized==0u||id==0u||out==0||m->active_root!=0u||
  release_pending(m)!=0)return -1;
 *out=0u;
 if(m->ops->table_pointer(m->ops->context,m->kernel_template_pml4,&src)!=0||src==0)return -1;
 for(i=256u;i<512u;i++)if((src[i]&NUS_X86_64_PTE_USER)!=0u)return -1;
 if(m->ops->allocate_table(m->ops->context,&root,&dst)!=0)return -1;
 if(!valid_root(root,m->physical_address_bits)||dst==0) {
  if(root!=0u&&m->ops->release_table(m->ops->context,root)!=0)m->pending_release_root=root;
  return -1;
 }
 for(i=0u;i<256u;i++)dst[i]=0u;
 for(i=256u;i<512u;i++)dst[i]=src[i];
 m->active_root=root;m->active_id=id;*out=root;return 0;
}
int nus_x86_64_native_root_destroy(void *ctx,uint64_t id,uint64_t root) {
 nus_x86_64_native_root_manager *m=ctx;uint64_t *e=0;unsigned i;
 if(m==0||m->initialized==0u||id==0u||m->active_id!=id||m->active_root!=root||
  !valid_root(root,m->physical_address_bits)||release_pending(m)!=0)return -1;
 if(m->ops->table_pointer(m->ops->context,root,&e)!=0||e==0)return -1;
 for(i=0u;i<256u;i++)if((e[i]&NUS_X86_64_PTE_PRESENT)!=0u)return -1;
 for(i=256u;i<512u;i++)if((e[i]&NUS_X86_64_PTE_USER)!=0u)return -1;
 if(m->ops->release_table(m->ops->context,root)!=0)return -1;
 m->active_root=0u;m->active_id=0u;return 0;
}
