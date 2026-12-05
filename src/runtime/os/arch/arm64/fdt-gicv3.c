/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-gicv3.h"
#include "fdt-header.h"
#include "freestanding/string.h"

#define TOK_BEGIN 1u
#define TOK_END_NODE 2u
#define TOK_PROP 3u
#define TOK_NOP 4u
#define TOK_END 9u
#define MAX_DEPTH 32u
#define MAX_REGIONS 16u

typedef struct gic_node {
    uint32_t ac, sc, reg_ac, reg_sc, reg_offset, reg_length, names_offset, names_length;
    uint32_t redist_regions;
    uint8_t have_reg, have_names, have_redist_regions;
    uint8_t compatible, disabled, have_status;
} gic_node_t;

static uint32_t rd32(const uint8_t *p) {
    return ((uint32_t)p[0]<<24)|((uint32_t)p[1]<<16)|((uint32_t)p[2]<<8)|p[3];
}
static uint64_t cells(const uint8_t *p, uint32_t count) {
    uint64_t v=0u; uint32_t i;
    for(i=0u;i<count;i++) v=(v<<32)|rd32(p+i*4u);
    return v;
}
static int prop_name(const uint8_t *s,uint32_t n,uint32_t off,const char *want) {
    if(off>=n || memchr(s+off,0,n-off)==0) return 0;
    return strcmp((const char *)(s+off),want)==0;
}
static size_t bounded_string_length(const char *s) {
    size_t length = 0u;
    while (s[length] != '\0') ++length;
    return length;
}
static int has_string(const uint8_t *p,uint32_t n,const char *want) {
    uint32_t off=0u;
    while(off<n) {
        const uint8_t *z=(const uint8_t *)memchr(p+off,0,n-off);
        uint32_t len;
        if(z==0) return -1;
        len=(uint32_t)(z-(p+off))+1u;
        if(bounded_string_length(want)+1u==len && memcmp(p+off,want,len)==0) return 1;
        off+=len;
    }
    return 0;
}
static int parse_reg_names(const uint8_t *p,uint32_t n,
                           uint32_t count,int *gicd_index) {
    uint32_t off=0u,index=0u; int found_d=0;
    *gicd_index=-1;
    while(off<n) {
        const uint8_t *z=(const uint8_t *)memchr(p+off,0,n-off);
        uint32_t len;
        if(z==0 || index>=count) return 0;
        len=(uint32_t)(z-(p+off))+1u;
        if(len==5u && memcmp(p+off,"GICD",5u)==0) {
            if(found_d) return 0;
            *gicd_index=(int)index; found_d=1;
        } else if(!(len==5u && memcmp(p+off,"GICR",5u)==0)) return 0;
        ++index; off+=len;
    }
    return index==count && found_d;
}

nusantara_arm64_fdt_gicv3_result_t nusantara_arm64_fdt_probe_gicv3(
    const void *input,size_t available_bytes,
    nusantara_arm64_fdt_gicv3_region_t *redistributors,
    size_t redistributor_capacity,nusantara_arm64_fdt_gicv3_t *result)
{
    const uint8_t *b=(const uint8_t *)input,*strings;
    gic_node_t stack[MAX_DEPTH];
    uint32_t total,so,sl,to,tl,pos,end,depth=0u;
    int root_seen=0,root_closed=0,terminated=0,found=0;
    nusantara_arm64_fdt_gicv3_t candidate;
    nusantara_arm64_fdt_gicv3_region_t temp[MAX_REGIONS];
    size_t temp_count=0u;

    if(result) memset(result,0,sizeof(*result));
    if(input==0 || result==0 ||
       (redistributor_capacity!=0u && redistributors==0) ||
       nusantara_arm64_fdt_validate_header(input,available_bytes,&total)!=NUSANTARA_ARM64_FDT_OK)
        return NUSANTARA_ARM64_FDT_GICV3_INVALID;
    so=rd32(b+8u); to=rd32(b+12u); tl=rd32(b+32u); sl=rd32(b+36u);
    if(so>total || sl>total-so || to>total || tl>total-to)
        return NUSANTARA_ARM64_FDT_GICV3_INVALID;
    strings=b+to; pos=so; end=so+sl;

    while(pos<end) {
        uint32_t token;
        if(end-pos<4u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
        token=rd32(b+pos); pos+=4u;
        if(token==TOK_BEGIN) {
            uint32_t n=0u,name_end,pad;
            if(depth>=MAX_DEPTH || (depth==0u && root_seen))
                return NUSANTARA_ARM64_FDT_GICV3_INVALID;
            while(pos<end && b[pos]!=0u) {++pos;++n;}
            if(pos>=end || n>=64u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
            if(depth==0u) {if(n!=0u)return NUSANTARA_ARM64_FDT_GICV3_INVALID;root_seen=1;}
            memset(&stack[depth],0,sizeof(stack[depth]));
            if(depth==0u) {stack[depth].ac=2u;stack[depth].sc=1u;}
            else {stack[depth].ac=stack[depth-1u].ac;stack[depth].sc=stack[depth-1u].sc;}
            stack[depth].reg_ac=stack[depth].ac;
            stack[depth].reg_sc=stack[depth].sc;
            name_end=pos+1u; pad=(4u-(name_end&3u))&3u;
            if(name_end>end || pad>end-name_end) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
            pos=name_end+pad; ++depth;
        } else if(token==TOK_END_NODE) {
            gic_node_t *node;
            if(depth==0u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
            node=&stack[depth-1u];
            if(node->compatible && !node->disabled) {
                uint32_t tuple,count,i,ac=node->reg_ac,sc=node->reg_sc;
                int gicd_index=0;
                if(found || node->disabled || !node->have_reg ||
                   (ac!=1u && ac!=2u) || (sc!=1u && sc!=2u))
                    return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                tuple=(ac+sc)*4u;
                if(node->reg_length==0u || node->reg_length%tuple!=0u)
                    return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                count=node->reg_length/tuple;
                if(count<2u || count-1u>MAX_REGIONS ||
                   count-1u>redistributor_capacity)
                    return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                if(node->have_names &&
                   !parse_reg_names(b+node->names_offset,node->names_length,count,&gicd_index))
                    return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                if(node->have_names && gicd_index!=0)
                    return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                if(node->have_redist_regions && node->redist_regions!=count-1u)
                    return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                memset(&candidate,0,sizeof(candidate)); temp_count=0u;
                for(i=0u;i<count;i++) {
                    const uint8_t *entry=b+node->reg_offset+i*tuple;
                    uint64_t base=cells(entry,ac),size=cells(entry+ac*4u,sc);
                    if(size==0u || base>UINT64_MAX-size ||
                       (base&0xffffu)!=0u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                    if(i==0u) {
                        if(size<0x10000u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                        candidate.distributor_base=base;
                        candidate.distributor_length=size;
                    } else {
                        if(size<0x20000u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                        temp[temp_count].base=base;
                        temp[temp_count].length=size;
                        ++temp_count;
                    }
                }
                candidate.redistributor_count=temp_count;
                found=1;
            }
            --depth;
            if(depth==0u) root_closed=1;
        } else if(token==TOK_PROP) {
            uint32_t len,nameoff,padded; gic_node_t *node; const uint8_t *value;
            if(depth==0u || end-pos<8u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
            len=rd32(b+pos); nameoff=rd32(b+pos+4u); pos+=8u;
            if(len>UINT32_MAX-3u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
            padded=(len+3u)&~3u;
            if(padded>end-pos || nameoff>=tl) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
            value=b+pos; node=&stack[depth-1u];
            if(prop_name(strings,tl,nameoff,"compatible")) {
                int match;
                if(node->compatible || len==0u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                match=has_string(value,len,"arm,gic-v3");
                if(match<0) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                node->compatible=(uint8_t)match;
            } else if(prop_name(strings,tl,nameoff,"reg")) {
                if(node->have_reg) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                node->have_reg=1u; node->reg_offset=pos; node->reg_length=len;
            } else if(prop_name(strings,tl,nameoff,"reg-names")) {
                if(node->have_names) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                node->have_names=1u; node->names_offset=pos; node->names_length=len;
            } else if(prop_name(strings,tl,nameoff,"#redistributor-regions")) {
                if(node->have_redist_regions || len!=4u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                node->have_redist_regions=1u; node->redist_regions=rd32(value);
            } else if(prop_name(strings,tl,nameoff,"status")) {
                if(node->have_status) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                node->have_status=1u;
                if(!((len==5u && memcmp(value,"okay",5u)==0) ||
                     (len==3u && memcmp(value,"ok",3u)==0))) node->disabled=1u;
            } else if(prop_name(strings,tl,nameoff,"#address-cells")) {
                if(len!=4u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                node->ac=rd32(value);
            } else if(prop_name(strings,tl,nameoff,"#size-cells")) {
                if(len!=4u) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
                node->sc=rd32(value);
            }
            pos+=padded;
        } else if(token==TOK_NOP) {
            continue;
        } else if(token==TOK_END) {
            if(depth!=0u || !root_seen || !root_closed || pos!=end)
                return NUSANTARA_ARM64_FDT_GICV3_INVALID;
            terminated=1; break;
        } else return NUSANTARA_ARM64_FDT_GICV3_INVALID;
    }
    if(!terminated) return NUSANTARA_ARM64_FDT_GICV3_INVALID;
    if(!found) return NUSANTARA_ARM64_FDT_GICV3_NOT_FOUND;
    *result=candidate;
    if(temp_count) memcpy(redistributors,temp,temp_count*sizeof(temp[0]));
    return NUSANTARA_ARM64_FDT_GICV3_VALID;
}
