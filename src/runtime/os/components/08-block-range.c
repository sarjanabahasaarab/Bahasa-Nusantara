#include "08-block-range.h"
nus_block_status nus_block_request_validate(nus_block_request r,uint64_t capacity){
 if(r.blocks==0u)return NUS_BLOCK_INVALID;
 if(r.lba>capacity||((uint64_t)r.blocks>capacity-r.lba))return NUS_BLOCK_OUT_OF_RANGE;
 return NUS_BLOCK_OK;
}

nus_block_status nus_block_request_buffer_validate(nus_block_request r,uint32_t block_size,size_t buffer_size){
 uint64_t required;
 if(r.blocks==0u||block_size==0u)return NUS_BLOCK_INVALID;
 if((uint64_t)r.blocks>UINT64_MAX/(uint64_t)block_size)return NUS_BLOCK_OUT_OF_RANGE;
 required=(uint64_t)r.blocks*(uint64_t)block_size;
 if(required>(uint64_t)SIZE_MAX||required>(uint64_t)buffer_size)return NUS_BLOCK_BUFFER_TOO_SMALL;
 return NUS_BLOCK_OK;
}
