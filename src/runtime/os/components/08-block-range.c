#include "08-block-range.h"
nus_block_status nus_block_request_validate(nus_block_request r,uint64_t capacity){
 if(r.blocks==0u)return NUS_BLOCK_INVALID;
 if(r.lba>capacity||((uint64_t)r.blocks>capacity-r.lba))return NUS_BLOCK_OUT_OF_RANGE;
 return NUS_BLOCK_OK;
}
