/* SPDX-License-Identifier: Apache-2.0 */
#include "memory-map.h"
#include "fdt-header.h"
static uint32_t rd32(const uint8_t*p){return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];}
static uint64_t rd64(const uint8_t*p){return ((uint64_t)rd32(p)<<32)|rd32(p+4);}
static int valid(const nusantara_os_memory_extent_t*r){return r->length!=0u&&r->base<=UINT64_MAX-r->length;}
static void sort(nusantara_os_memory_extent_t*a,size_t n){size_t i;for(i=1;i<n;++i){nusantara_os_memory_extent_t v=a[i];size_t j=i;while(j&&a[j-1].base>v.base){a[j]=a[j-1];--j;}a[j]=v;}}
static size_t merge(nusantara_os_memory_extent_t*a,size_t n){size_t i,w=0;for(i=0;i<n;++i){if(w==0){a[w++]=a[i];}else{uint64_t end=a[w-1].base+a[w-1].length,next=a[i].base+a[i].length;if(a[i].base<=end){if(next>end)a[w-1].length=next-a[w-1].base;}else a[w++]=a[i];}}return w;}
nusantara_arm64_memory_map_status_t nusantara_arm64_fdt_extract_reserve_map(
 const void*input,size_t available,nusantara_os_memory_extent_t*out,size_t cap,size_t*count){
 const uint8_t*b=(const uint8_t*)input;uint32_t total,off;size_t n=0;
 if(!input||!count||(cap&&!out))return NUSANTARA_ARM64_MEMORY_MAP_INVALID_ARGUMENT;
 if(nusantara_arm64_fdt_validate_header(input,available,&total)!=NUSANTARA_ARM64_FDT_OK)return NUSANTARA_ARM64_MEMORY_MAP_INVALID_FDT;
 off=rd32(b+16);
 for(;;){uint64_t base,len;if(off>total||total-off<16u)return NUSANTARA_ARM64_MEMORY_MAP_INVALID_FDT;
 base=rd64(b+off);len=rd64(b+off+8);off+=16u;if(base==0u&&len==0u)break;
 if(!len||base>UINT64_MAX-len)return NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE;
 if(n>=cap)return NUSANTARA_ARM64_MEMORY_MAP_CAPACITY;out[n].base=base;out[n].length=len;++n;}
 *count=n;return NUSANTARA_ARM64_MEMORY_MAP_OK;
}
nusantara_arm64_memory_map_status_t nusantara_arm64_memory_map_normalize(
 const nusantara_os_memory_extent_t*ri,size_t rc,const nusantara_os_memory_extent_t*si,size_t sc,
 nusantara_os_memory_extent_t*ro,size_t rcap,size_t*rn,
 nusantara_os_memory_extent_t*so,size_t scap,size_t*sn){
 size_t i,nr,ns,w;
 if(!ri||!rc||!ro||!rn||!sn||(sc&&(!si||!so)))return NUSANTARA_ARM64_MEMORY_MAP_INVALID_ARGUMENT;
 if(rc>rcap||sc>scap)return NUSANTARA_ARM64_MEMORY_MAP_CAPACITY;
 for(i=0;i<rc;++i)if(!valid(&ri[i]))return NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE;
 for(i=0;i<sc;++i)if(!valid(&si[i]))return NUSANTARA_ARM64_MEMORY_MAP_INVALID_RANGE;
 for(i=0;i<rc;++i)ro[i]=ri[i];for(i=0;i<sc;++i)so[i]=si[i];
 sort(ro,rc);sort(so,sc);nr=merge(ro,rc);ns=merge(so,sc);
 /* Intersect reservations with RAM: firmware may describe reserved MMIO too. */
 w=0;
 for(i=0;i<ns;++i){uint64_t rs=so[i].base,re=rs+so[i].length;size_t j;
  for(j=0;j<nr;++j){uint64_t ms=ro[j].base,me=ms+ro[j].length;
   uint64_t lo=rs>ms?rs:ms,hi=re<me?re:me;
   if(lo<hi){if(w>=scap)return NUSANTARA_ARM64_MEMORY_MAP_CAPACITY;so[w].base=lo;so[w].length=hi-lo;++w;}
  }
 }
 ns=w;sort(so,ns);ns=merge(so,ns);*rn=nr;*sn=ns;return NUSANTARA_ARM64_MEMORY_MAP_OK;
}
