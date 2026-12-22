#ifndef NUSANTARA_COMPONENT_08_BLOCK_RANGE_H
#define NUSANTARA_COMPONENT_08_BLOCK_RANGE_H
#include <stdint.h>
typedef struct { uint64_t lba; uint32_t blocks; } nus_block_request;
typedef enum { NUS_BLOCK_OK=0,NUS_BLOCK_INVALID=-1,NUS_BLOCK_OUT_OF_RANGE=-2 } nus_block_status;
nus_block_status nus_block_request_validate(nus_block_request request,uint64_t capacity_blocks);
#endif
