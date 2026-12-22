#ifndef NUSANTARA_COMPONENT_03_MEMORY_RANGE_H
#define NUSANTARA_COMPONENT_03_MEMORY_RANGE_H
#include <stdint.h>
typedef struct { uint64_t base; uint64_t length; } nus_memory_range;
int nus_memory_range_valid(nus_memory_range range);
int nus_memory_range_contains(nus_memory_range outer,nus_memory_range inner);
int nus_memory_ranges_overlap(nus_memory_range a,nus_memory_range b);
#endif
