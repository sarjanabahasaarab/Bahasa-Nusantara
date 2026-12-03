/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "fdt-gicv3.h"

static uint8_t blob[512];
static const char *names[]={"#address-cells","#size-cells","compatible","reg","reg-names","status"};
static uint32_t offsets[6],p,strings_at,strings_len;
static void word(uint32_t v){blob[p++]=(uint8_t)(v>>24);blob[p++]=(uint8_t)(v>>16);blob[p++]=(uint8_t)(v>>8);blob[p++]=(uint8_t)v;}
static void token(uint32_t v){word(v);}
static void prop(uint32_t id,const uint8_t *v,uint32_t n){
 uint32_t i;token(3u);word(n);word(offsets[id]);for(i=0;i<n;i++)blob[p++]=v[i];while(p&3u)blob[p++]=0u;
}
static void prop32(uint32_t id,uint32_t v){uint8_t b[4]={(uint8_t)(v>>24),(uint8_t)(v>>16),(uint8_t)(v>>8),(uint8_t)v};prop(id,b,4u);}
static void pair(uint8_t *b,uint64_t a,uint64_t n){unsigned i;for(i=0;i<8;i++){b[i]=(uint8_t)(a>>(56u-i*8u));b[8u+i]=(uint8_t)(n>>(56u-i*8u));}}
static void make(int compatible,int disabled,int named,int badreg,int invalidbase){
 uint32_t i,off=0u,struct_at=56u;uint8_t regs[32],regnames[9];
 memset(blob,0,sizeof(blob));for(i=0;i<6;i++){offsets[i]=off;off+=(uint32_t)strlen(names[i])+1u;}strings_len=off;
 p=struct_at;token(1u);blob[p++]=0u;while(p&3u)blob[p++]=0u;
 prop32(0u,2u);prop32(1u,2u);
 token(1u);memcpy(blob+p,"intc",5u);p+=5u;while(p&3u)blob[p++]=0u;
 if(compatible){const uint8_t c[]="arm,gic-v3";prop(2u,c,sizeof(c));}
 /* Child cell widths must not reinterpret this node's own reg property. */
 prop32(0u,1u);prop32(1u,1u);
 pair(regs,invalidbase?0x08000001u:0x08000000u,0x10000u);pair(regs+16u,0x080a0000u,0x20000u);prop(3u,regs,badreg?31u:32u);
 if(named){memcpy(regnames,"GICD\0GICR\0",10u);prop(4u,regnames,10u);}
 if(disabled){const uint8_t s[]="disabled";prop(5u,s,sizeof(s));}
 token(2u);token(2u);token(9u);strings_at=p;
 for(i=0;i<6;i++)memcpy(blob+strings_at+offsets[i],names[i],strlen(names[i])+1u);
 {uint32_t total=strings_at+strings_len;uint32_t vals[9]={total,struct_at,strings_at,40u,17u,16u,0u,strings_len,p-struct_at};
  for(i=0;i<9;i++){uint32_t at=4u+i*4u,v=vals[i];blob[at]=(uint8_t)(v>>24);blob[at+1]=(uint8_t)(v>>16);blob[at+2]=(uint8_t)(v>>8);blob[at+3]=(uint8_t)v;}}
 blob[0]=0xd0;blob[1]=0x0d;blob[2]=0xfe;blob[3]=0xed;
 blob[8]=0;blob[9]=0;blob[10]=0;blob[11]=(uint8_t)struct_at;
 blob[12]=(uint8_t)(strings_at>>24);blob[13]=(uint8_t)(strings_at>>16);blob[14]=(uint8_t)(strings_at>>8);blob[15]=(uint8_t)strings_at;
 blob[16]=0;blob[17]=0;blob[18]=0;blob[19]=40u;
 blob[32]=(uint8_t)(strings_len>>24);blob[33]=(uint8_t)(strings_len>>16);blob[34]=(uint8_t)(strings_len>>8);blob[35]=(uint8_t)strings_len;
 {uint32_t n=p-struct_at;blob[36]=(uint8_t)(n>>24);blob[37]=(uint8_t)(n>>16);blob[38]=(uint8_t)(n>>8);blob[39]=(uint8_t)n;}
}
int main(void){
 nusantara_arm64_fdt_gicv3_t out;nusantara_arm64_fdt_gicv3_region_t r[2];
 make(1,0,1,0,0);assert(nusantara_arm64_fdt_probe_gicv3(blob,sizeof(blob),r,2u,&out)==NUSANTARA_ARM64_FDT_GICV3_VALID);
 assert(out.distributor_base==0x08000000u&&out.distributor_length==0x10000u);
 assert(out.redistributor_count==1u&&r[0].base==0x080a0000u&&r[0].length==0x20000u);
 make(0,0,0,0,0);assert(nusantara_arm64_fdt_probe_gicv3(blob,sizeof(blob),r,2u,&out)==NUSANTARA_ARM64_FDT_GICV3_NOT_FOUND);
 make(1,1,0,0,0);assert(nusantara_arm64_fdt_probe_gicv3(blob,sizeof(blob),r,2u,&out)==NUSANTARA_ARM64_FDT_GICV3_NOT_FOUND);
 make(1,0,0,0,0);assert(nusantara_arm64_fdt_probe_gicv3(blob,sizeof(blob),r,2u,&out)==NUSANTARA_ARM64_FDT_GICV3_VALID);\n make(1,0,0,0,0);assert(nusantara_arm64_fdt_probe_gicv3(blob,sizeof(blob),r,0u,&out)==NUSANTARA_ARM64_FDT_GICV3_INVALID);\n make(1,0,0,1,0);assert(nusantara_arm64_fdt_probe_gicv3(blob,sizeof(blob),r,2u,&out)==NUSANTARA_ARM64_FDT_GICV3_INVALID);\n make(1,0,0,0,1);assert(nusantara_arm64_fdt_probe_gicv3(blob,sizeof(blob),r,2u,&out)==NUSANTARA_ARM64_FDT_GICV3_INVALID);
 make(1,0,1,0,0);blob[0]=0u;assert(nusantara_arm64_fdt_probe_gicv3(blob,sizeof(blob),r,2u,&out)==NUSANTARA_ARM64_FDT_GICV3_INVALID);
 return 0;
}
