/* SPDX-License-Identifier: Apache-2.0 */
#include "gicv3-secondary.h"
#include "freestanding/string.h"

nusantara_gicv3_status_t nusantara_gicv3_secondary_cpu_init(
 const nusantara_gicv3_t *primary,
 uintptr_t redistributor_region_base, uintptr_t redistributor_region_size,
 uint64_t target_mpidr, nusantara_gicv3_read64_fn read64,
 void *read64_context, const nusantara_gicv3_cpu_interface_t *cpu_interface,
 nusantara_gicv3_t *secondary)
{
 nusantara_gicv3_t candidate;
 uintptr_t redistributor = 0u;
 nusantara_gicv3_status_t status;

 if (primary == 0 || secondary == 0 || read64 == 0 ||
     cpu_interface == 0 || primary->distributor_ready == 0u ||
     primary->poll_limit == 0u || primary->mmio.read32 == 0 ||
     primary->mmio.write32 == 0 || primary->mmio.read64 == 0 ||
     primary->mmio.write64 == 0 || primary->mmio.barrier == 0)
  return NUSANTARA_GICV3_INVALID_ARGUMENT;

 status = nusantara_gicv3_find_redistributor(
     redistributor_region_base, redistributor_region_size, target_mpidr,
     read64, read64_context, &redistributor);
 if (status != NUSANTARA_GICV3_OK) return status;

 memset(&candidate, 0, sizeof(candidate));
 candidate.mmio = primary->mmio;
 candidate.distributor_base = primary->distributor_base;
 candidate.interrupt_count = primary->interrupt_count;
 candidate.poll_limit = primary->poll_limit;
 candidate.distributor_ready = primary->distributor_ready;

 status = nusantara_gicv3_redistributor_wake(&candidate, redistributor);
 if (status != NUSANTARA_GICV3_OK) return status;
 status = nusantara_gicv3_cpu_interface_enable(&candidate, cpu_interface);
 if (status != NUSANTARA_GICV3_OK) return status;

 *secondary = candidate;
 return NUSANTARA_GICV3_OK;
}
