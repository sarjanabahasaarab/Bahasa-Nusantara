#include "03-memory-range.h"
#include <stdint.h>
int nus_memory_range_valid(nus_memory_range r){return r.length!=0u&&r.base<=UINT64_MAX-r.length;}
int nus_memory_range_contains(nus_memory_range a,nus_memory_range b){
 if(!nus_memory_range_valid(a)||!nus_memory_range_valid(b))return 0;
 return b.base>=a.base&&b.base-a.base<=a.length&&b.length<=a.length-(b.base-a.base);
}
int nus_memory_ranges_overlap(nus_memory_range a,nus_memory_range b){
 if(!nus_memory_range_valid(a)||!nus_memory_range_valid(b))return 0;
 return a.base<b.base+b.length&&b.base<a.base+a.length;
}
