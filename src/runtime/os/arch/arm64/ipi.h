/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_IPI_H
#define NUSANTARA_ARM64_IPI_H
#include "gicv3.h"
#include <stdint.h>
#define NUSANTARA_ARM64_IPI_MAILBOX_MAGIC UINT64_C(0x4e55534149504942)
#define NUSANTARA_ARM64_IPI_MAX_MESSAGE_BITS 64u
typedef enum nusantara_arm64_ipi_status {
 NUSANTARA_ARM64_IPI_OK=0, NUSANTARA_ARM64_IPI_INVALID_ARGUMENT,
 NUSANTARA_ARM64_IPI_NOT_INITIALIZED, NUSANTARA_ARM64_IPI_INVALID_MESSAGE,
 NUSANTARA_ARM64_IPI_PUBLISH_FAILED, NUSANTARA_ARM64_IPI_TRANSPORT_FAILED,
 NUSANTARA_ARM64_IPI_ACK_TIMEOUT
} nusantara_arm64_ipi_status_t;
typedef enum nusantara_arm64_ipi_message {
 NUSANTARA_ARM64_IPI_RESCHEDULE=0, NUSANTARA_ARM64_IPI_CALL_FUNCTION=1,
 NUSANTARA_ARM64_IPI_TLB_SHOOTDOWN=2, NUSANTARA_ARM64_IPI_CPU_STOP=3
} nusantara_arm64_ipi_message_t;
typedef struct nusantara_arm64_ipi_mailbox {
 _Alignas(64) uint64_t magic; uint32_t logical_id; uint32_t ready;
 uint64_t target_mpidr; uint64_t pending; uint64_t request_seq; uint64_t ack_seq;
 /* Held by the end-to-end SMP gate until the matching ACK is observed. */
 uint32_t send_lock; uint8_t reserved[12];
} nusantara_arm64_ipi_mailbox_t;
typedef int (*nusantara_arm64_ipi_publish_fn)(void *,const nusantara_arm64_ipi_mailbox_t *);
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_mailbox_init(nusantara_arm64_ipi_mailbox_t *,uint32_t,uint64_t);
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_send_tracked(nusantara_arm64_ipi_mailbox_t *,uint32_t,uint32_t,const nusantara_gicv3_sgi_transport_t *,nusantara_arm64_ipi_publish_fn,void *,uint64_t *);
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_send(nusantara_arm64_ipi_mailbox_t *,uint32_t,uint32_t,const nusantara_gicv3_sgi_transport_t *,nusantara_arm64_ipi_publish_fn,void *);
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_wait_ack(const nusantara_arm64_ipi_mailbox_t *,uint64_t,uint32_t);
typedef int (*nusantara_arm64_ipi_message_fn)(void *,uint32_t);
typedef struct nusantara_arm64_ipi_dispatch { nusantara_arm64_ipi_mailbox_t *mailbox; uint32_t sgi_intid; void *message_context; nusantara_arm64_ipi_message_fn handle_message; } nusantara_arm64_ipi_dispatch_t;
int nusantara_arm64_ipi_handle_sgi(void *,uint32_t);
uint64_t nusantara_arm64_ipi_take_pending(nusantara_arm64_ipi_mailbox_t *);
#endif
