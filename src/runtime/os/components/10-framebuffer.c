#include "10-framebuffer.h"
#include <stdint.h>
int nus_framebuffer_validate(nus_framebuffer f,size_t mapped){
 uint64_t row,total;
 if(f.address==0u||f.width==0u||f.height==0u)return 0;
 if(f.bytes_per_pixel!=2u&&f.bytes_per_pixel!=3u&&f.bytes_per_pixel!=4u)return 0;
 row=(uint64_t)f.width*f.bytes_per_pixel;
 if(row>UINT32_MAX||f.pitch<row)return 0;
 total=(uint64_t)f.pitch*f.height;
 if(total>SIZE_MAX||total>(uint64_t)mapped)return 0;
 return 1;
}
