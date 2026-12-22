#include "02-kernel-contract.h"
#include <stddef.h>
static int range_end(uint64_t start,uint64_t size,uint64_t *end){if(size==0u||start>UINT64_MAX-size)return 0;*end=start+size;return 1;}
nus_kernel_status nus_kernel_handoff_validate(const nus_kernel_handoff *h){
 uint64_t image_end,stack_end;
 if(!h||h->cpu_mode!=64u||h->entry==0u||(h->entry&0xFu)!=0u)return NUS_KERNEL_INVALID;
 if(!range_end(h->image_start,h->image_size,&image_end)||!range_end(h->stack_start,h->stack_size,&stack_end))return NUS_KERNEL_OVERFLOW;
 if(h->entry<h->image_start||h->entry>=image_end)return NUS_KERNEL_INVALID;
 if(h->stack_start<image_end&&h->image_start<stack_end)return NUS_KERNEL_INVALID;
 return NUS_KERNEL_OK;
}
