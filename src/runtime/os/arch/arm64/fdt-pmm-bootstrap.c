/* SPDX-License-Identifier: Apache-2.0 */
#include "fdt-pmm-bootstrap.h"
#include "fdt-memory.h"
#include "fdt-header.h"

static int extra_reservation_inside_ram(
 const nusantara_os_memory_extent_t *ram, size_t ram_count,
 const nusantara_os_memory_extent_t *reservation)
{
 size_t i;
 uint64_t end;
 if (!ram || !reservation || reservation->length==0u ||
     reservation->base>UINT64_MAX-reservation->length)
  return 0;
 end=reservation->base+reservation->length;
 for (i=0u;i<ram_count;++i) {
  uint64_t ram_end;
  if (ram[i].length==0u || ram[i].base>UINT64_MAX-ram[i].length)
   return 0;
  ram_end=ram[i].base+ram[i].length;
  if (reservation->base>=ram[i].base && end<=ram_end)
   return 1;
 }
 return 0;
}

nusantara_arm64_fdt_pmm_status_t nusantara_arm64_fdt_pmm_bootstrap(
 const void *fdt, size_t fdt_available_bytes,
 nusantara_os_physical_frame_allocator_t *allocator,
 uint8_t *state_map, size_t state_map_bytes,
 nusantara_os_memory_extent_t *ram_input, size_t ram_input_capacity,
 nusantara_os_memory_extent_t *reserved_input, size_t reserved_input_capacity,
 nusantara_os_memory_extent_t *ram_normalized, size_t ram_normalized_capacity,
 size_t *ram_normalized_count,
 nusantara_os_memory_extent_t *reserved_normalized,
 size_t reserved_normalized_capacity, size_t *reserved_normalized_count,
 const nusantara_os_memory_extent_t *extra_reservations,
 size_t extra_reservation_count)
{
 nusantara_arm64_fdt_memory_result_t extracted = {0u,0u};
 size_t reserve_map_count=0u, combined_reserved_count;
 nusantara_arm64_memory_map_status_t map_status;
 nusantara_arm64_boot_memory_status_t boot_status;
 uint32_t total_size=0u;
 /* Never expose counts left by an earlier successful bootstrap on failure. */
 if (ram_normalized_count) *ram_normalized_count=0u;
 if (reserved_normalized_count) *reserved_normalized_count=0u;
 if (!fdt || !allocator || !state_map || !ram_input || !reserved_input ||
     !ram_normalized || !ram_normalized_count || !reserved_normalized ||
     !reserved_normalized_count ||
     (extra_reservation_count && !extra_reservations))
  return NUSANTARA_ARM64_FDT_PMM_INVALID_ARGUMENT;
 if (nusantara_arm64_fdt_validate_header(fdt,fdt_available_bytes,&total_size)
     !=NUSANTARA_ARM64_FDT_OK)
  return NUSANTARA_ARM64_FDT_PMM_FDT_ERROR;
 if (!nusantara_arm64_fdt_extract_memory(fdt,total_size,ram_input,
     ram_input_capacity,reserved_input,reserved_input_capacity,&extracted))
  return NUSANTARA_ARM64_FDT_PMM_FDT_ERROR;
 if (!extracted.memory_count || extracted.memory_count>ram_normalized_capacity ||
     extracted.reserved_count>reserved_input_capacity)
  return NUSANTARA_ARM64_FDT_PMM_CAPACITY;
 /* Kernel, DTB and bitmap reservations are mandatory safety boundaries.
  * Unlike firmware/MMIO ranges, they must never be silently clipped away. */
 {
  size_t i;
  for (i=0u;i<extra_reservation_count;++i)
   if (!extra_reservation_inside_ram(ram_input,extracted.memory_count,
                                    &extra_reservations[i]))
    return NUSANTARA_ARM64_FDT_PMM_MAP_ERROR;
 }
 combined_reserved_count=extracted.reserved_count;
 if (nusantara_arm64_fdt_extract_reserve_map(fdt,total_size,
     reserved_input+combined_reserved_count,
     reserved_input_capacity-combined_reserved_count,&reserve_map_count)
     !=NUSANTARA_ARM64_MEMORY_MAP_OK)
  return NUSANTARA_ARM64_FDT_PMM_FDT_ERROR;
 combined_reserved_count+=reserve_map_count;
 if (extra_reservation_count>reserved_input_capacity-combined_reserved_count)
  return NUSANTARA_ARM64_FDT_PMM_CAPACITY;
 {
  size_t i;
  for (i=0u;i<extra_reservation_count;++i)
   reserved_input[combined_reserved_count+i]=extra_reservations[i];
 }
 combined_reserved_count+=extra_reservation_count;
 map_status=nusantara_arm64_memory_map_normalize(ram_input,
     extracted.memory_count,reserved_input,combined_reserved_count,
     ram_normalized,ram_normalized_capacity,ram_normalized_count,
     reserved_normalized,reserved_normalized_capacity,reserved_normalized_count);
 if (map_status==NUSANTARA_ARM64_MEMORY_MAP_CAPACITY)
  return NUSANTARA_ARM64_FDT_PMM_CAPACITY;
 if (map_status!=NUSANTARA_ARM64_MEMORY_MAP_OK)
  return NUSANTARA_ARM64_FDT_PMM_MAP_ERROR;
 boot_status=nusantara_arm64_boot_memory_init_from_map(allocator,
     ram_normalized,*ram_normalized_count,state_map,state_map_bytes,
     reserved_normalized,*reserved_normalized_count);
 if (boot_status!=NUSANTARA_ARM64_BOOT_MEMORY_OK) {
  /* Normalization may already have published counts; retract them on PMM failure. */
  *ram_normalized_count=0u;
  *reserved_normalized_count=0u;
  return NUSANTARA_ARM64_FDT_PMM_BOOT_MEMORY_ERROR;
 }
 return NUSANTARA_ARM64_FDT_PMM_OK;
}
