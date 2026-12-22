#ifndef NUSANTARA_COMPONENT_19_GPT_PARTITION_H
#define NUSANTARA_COMPONENT_19_GPT_PARTITION_H
#include <stdint.h>
typedef struct { uint64_t first_lba; uint64_t last_lba; } nus_gpt_partition_range;
int nus_gpt_partition_range_valid(nus_gpt_partition_range range,uint64_t disk_sectors);
int nus_gpt_partition_ranges_overlap(nus_gpt_partition_range a,nus_gpt_partition_range b);
#endif
