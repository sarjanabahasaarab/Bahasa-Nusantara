#include "19-gpt-partition.h"
int nus_gpt_partition_range_valid(nus_gpt_partition_range r,uint64_t sectors){
 return sectors>1u&&r.first_lba>=2u&&r.first_lba<=r.last_lba&&r.last_lba<sectors-1u;
}
int nus_gpt_partition_ranges_overlap(nus_gpt_partition_range a,nus_gpt_partition_range b){
 if(a.first_lba>a.last_lba||b.first_lba>b.last_lba)return 0;
 return a.first_lba<=b.last_lba&&b.first_lba<=a.last_lba;
}
