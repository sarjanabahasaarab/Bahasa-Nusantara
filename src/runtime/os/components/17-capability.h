#ifndef NUSANTARA_COMPONENT_17_CAPABILITY_H
#define NUSANTARA_COMPONENT_17_CAPABILITY_H
#include <stdint.h>
typedef struct { uint64_t subject; uint64_t object; uint32_t rights; uint32_t generation; } nus_capability;
int nus_capability_authorizes(const nus_capability *cap,uint64_t subject,uint64_t object,uint32_t requested,uint32_t generation);
#endif
