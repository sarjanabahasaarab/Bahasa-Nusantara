#ifndef NUSANTARA_COMPONENT_02_KERNEL_CONTRACT_H
#define NUSANTARA_COMPONENT_02_KERNEL_CONTRACT_H
#include <stdint.h>
typedef struct { uint64_t entry; uint64_t image_start; uint64_t image_size; uint64_t stack_start; uint64_t stack_size; uint32_t cpu_mode; } nus_kernel_handoff;
typedef enum { NUS_KERNEL_OK=0,NUS_KERNEL_INVALID=-1,NUS_KERNEL_OVERFLOW=-2 } nus_kernel_status;
nus_kernel_status nus_kernel_handoff_validate(const nus_kernel_handoff *handoff);
#endif
