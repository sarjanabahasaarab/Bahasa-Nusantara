/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_IPI_H
#define NUSANTARA_ARM64_IPI_H

#include "gicv3.h"
#include <stdint.h>

#define NUSANTARA_ARM64_IPI_MAILBOX_MAGIC UINT64_C(0x4e55534149504942)
#define NUSANTARA_ARM64_IPI_MAX_MESSAGE_BITS 64u

typedef enum nusantara_arm64_ipi_status {
    NUSANTARA_ARM64_IPI_OK = 0,
    NUSANTARA_ARM64_IPI_INVALID_ARGUMENT,
    NUSANTARA_ARM64_IPI_NOT_INITIALIZED,
    NUSANTARA_ARM64_IPI_INVALID_MESSAGE,
    NUSANTARA_ARM64_IPI_PUBLISH_FAILED,
    NUSANTARA_ARM64_IPI_TRANSPORT_FAILED
} nusantara_arm64_ipi_status_t;

typedef enum nusantara_arm64_ipi_message {
    NUSANTARA_ARM64_IPI_RESCHEDULE = 0,
    NUSANTARA_ARM64_IPI_CALL_FUNCTION = 1,
    NUSANTARA_ARM64_IPI_TLB_SHOOTDOWN = 2,
    NUSANTARA_ARM64_IPI_CPU_STOP = 3
} nusantara_arm64_ipi_message_t;

/* Shared cache-coherent memory; align to isolate each CPU's mailbox cache line. */
typedef struct nusantara_arm64_ipi_mailbox {
    _Alignas(64) uint64_t magic;
    uint32_t logical_id;
    uint32_t ready;
    uint64_t target_mpidr;
    uint64_t pending;
    uint8_t reserved[32];
} nusantara_arm64_ipi_mailbox_t;

typedef int (*nusantara_arm64_ipi_publish_fn)(
    void *context, const nusantara_arm64_ipi_mailbox_t *mailbox);

nusantara_arm64_ipi_status_t nusantara_arm64_ipi_mailbox_init(
    nusantara_arm64_ipi_mailbox_t *mailbox, uint32_t logical_id,
    uint64_t target_mpidr);

/*
 * Publish a message bit then send an SGI. publish() must make the mailbox
 * visible to the target PE (cache clean + platform barriers if needed).
 * A failed SGI leaves the bit pending so the caller can retry safely.
 */
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_send(
    nusantara_arm64_ipi_mailbox_t *target, uint32_t message,
    uint32_t sgi_intid, const nusantara_gicv3_sgi_transport_t *transport,
    nusantara_arm64_ipi_publish_fn publish, void *publish_context);

typedef int (*nusantara_arm64_ipi_message_fn)(
    void *context, uint32_t message);

typedef struct nusantara_arm64_ipi_dispatch {
    nusantara_arm64_ipi_mailbox_t *mailbox;
    uint32_t sgi_intid;
    void *message_context;
    nusantara_arm64_ipi_message_fn handle_message;
} nusantara_arm64_ipi_dispatch_t;

/* Suitable as irq-runtime's SGI callback; returns nonzero when messages handled. */
int nusantara_arm64_ipi_handle_sgi(void *context, uint32_t intid);

/* Called by the target CPU's SGI handler; atomically consumes all pending bits. */
uint64_t nusantara_arm64_ipi_take_pending(
    nusantara_arm64_ipi_mailbox_t *local_mailbox);

#endif
