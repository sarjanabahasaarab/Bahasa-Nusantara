/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_GICV3_SECONDARY_H
#define NUSANTARA_ARM64_GICV3_SECONDARY_H
#include "gicv3.h"
/* Per-PE bring-up result. Output is assigned only after all steps succeed. */
nusantara_gicv3_status_t nusantara_gicv3_secondary_cpu_init(
 const nusantara_gicv3_t *primary,
 uintptr_t redistributor_region_base, uintptr_t redistributor_region_size,
 uint64_t target_mpidr, nusantara_gicv3_read64_fn read64,
 void *read64_context, const nusantara_gicv3_cpu_interface_t *cpu_interface,
 nusantara_gicv3_t *secondary);
#endif
