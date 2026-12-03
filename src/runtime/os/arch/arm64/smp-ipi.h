/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_SMP_IPI_H
#define NUSANTARA_ARM64_SMP_IPI_H
#include "gicv3.h"
#include "ipi.h"
#include "secondary-boot.h"
#include <stdint.h>
typedef enum nusantara_arm64_smp_ipi_status {
 NUSANTARA_ARM64_SMP_IPI_ACKNOWLEDGED=0,
 NUSANTARA_ARM64_SMP_IPI_INVALID_ARGUMENT,
 NUSANTARA_ARM64_SMP_IPI_CPU_NOT_ONLINE,
 NUSANTARA_ARM64_SMP_IPI_GIC_NOT_READY,
 NUSANTARA_ARM64_SMP_IPI_MAILBOX_MISMATCH,
 NUSANTARA_ARM64_SMP_IPI_SEND_FAILED,
 NUSANTARA_ARM64_SMP_IPI_ACK_TIMEOUT,
 NUSANTARA_ARM64_SMP_IPI_MAILBOX_BUSY
} nusantara_arm64_smp_ipi_status_t;
/*
 * End-to-end software gate for one already-ONLINE target PE.
 * The transport issues a unicast SGI; publish performs platform cache
 * maintenance/barriers. ACKNOWLEDGED means the target IPI handler completed
 * its message callback, not merely that PSCI or the SGI write succeeded.
 * One outstanding request per mailbox is allowed. If a pre-existing request
 * is detected after acquiring the gate lock, this call releases only its own
 * lock and leaves the old request untouched. Failed or timed-out sends leave
 * the mailbox locked until platform recovery/reinitialization.
 */
nusantara_arm64_smp_ipi_status_t nusantara_arm64_smp_ipi_send_online(
 const nusantara_arm64_secondary_boot_t *target_boot,
 const nusantara_gicv3_t *target_gic,
 nusantara_arm64_ipi_mailbox_t *target_mailbox,
 uint32_t message, uint32_t sgi_intid,
 const nusantara_gicv3_sgi_transport_t *transport,
 nusantara_arm64_ipi_publish_fn publish, void *publish_context,
 uint32_t ack_poll_limit, uint64_t *acknowledged_sequence);
#endif
