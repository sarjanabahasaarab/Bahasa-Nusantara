/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FDT_PSCI_H
#define NUSANTARA_ARM64_FDT_PSCI_H
#include <stddef.h>
#include <stdint.h>
#include "psci.h"

typedef enum nusantara_arm64_fdt_psci_status {
    NUSANTARA_ARM64_FDT_PSCI_OK = 0,
    NUSANTARA_ARM64_FDT_PSCI_INVALID_ARGUMENT,
    NUSANTARA_ARM64_FDT_PSCI_INVALID_FDT,
    NUSANTARA_ARM64_FDT_PSCI_NOT_FOUND,
    NUSANTARA_ARM64_FDT_PSCI_UNSUPPORTED,
    NUSANTARA_ARM64_FDT_PSCI_INVALID_NODE
} nusantara_arm64_fdt_psci_status_t;

/* Read the root /psci node's supported compatible and method properties.
 * This discovers the firmware conduit only; it does not invoke PSCI.
 */
nusantara_arm64_fdt_psci_status_t nusantara_arm64_fdt_get_psci_conduit(
    const void *blob, size_t available_bytes,
    nusantara_arm64_psci_conduit_t *conduit);
#endif
