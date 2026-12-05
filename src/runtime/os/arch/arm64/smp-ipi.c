/* SPDX-License-Identifier: Apache-2.0 */
#include "smp-ipi.h"
nusantara_arm64_smp_ipi_status_t nusantara_arm64_smp_ipi_send_online(
 const nusantara_arm64_secondary_boot_t *boot,const nusantara_gicv3_t *gic,
 nusantara_arm64_ipi_mailbox_t *mailbox,uint32_t message,uint32_t sgi,
 const nusantara_gicv3_sgi_transport_t *transport,
 nusantara_arm64_ipi_publish_fn publish,void *publish_context,
 uint32_t poll_limit,uint64_t *acknowledged_sequence)
{
 uint64_t sequence=0u;
 uint32_t expected=0u;
 nusantara_arm64_smp_ipi_status_t result;
 if(!boot||!gic||!mailbox||!transport||!publish||!acknowledged_sequence||poll_limit==0u||
    message>=NUSANTARA_ARM64_IPI_MAX_MESSAGE_BITS)
  return NUSANTARA_ARM64_SMP_IPI_INVALID_ARGUMENT;
 *acknowledged_sequence=0u;
 if(nusantara_arm64_secondary_get_state(boot)!=NUSANTARA_ARM64_SECONDARY_ONLINE)
  return NUSANTARA_ARM64_SMP_IPI_CPU_NOT_ONLINE;
 if(!gic->distributor_ready||!gic->redistributor_ready||!gic->cpu_interface_ready||
    gic->redistributor_base==0u)
  return NUSANTARA_ARM64_SMP_IPI_GIC_NOT_READY;
 if((((uintptr_t)mailbox&63u)!=0u)||
    mailbox->magic!=NUSANTARA_ARM64_IPI_MAILBOX_MAGIC||
    __atomic_load_n(&mailbox->ready,__ATOMIC_ACQUIRE)!=1u||
    mailbox->logical_id!=boot->logical_id||
    mailbox->target_mpidr!=boot->target_mpidr)
  return NUSANTARA_ARM64_SMP_IPI_MAILBOX_MISMATCH;
 if(!__atomic_compare_exchange_n(&mailbox->send_lock,&expected,1u,0,
      __ATOMIC_ACQUIRE,__ATOMIC_RELAXED))
  return NUSANTARA_ARM64_SMP_IPI_MAILBOX_BUSY;
 /*
  * A lock-free legacy sender may have left an unacknowledged request. Do not
  * advance its sequence or claim a later request can safely reuse this slot.
  */
 if(__atomic_load_n(&mailbox->request_seq,__ATOMIC_ACQUIRE)!=
    __atomic_load_n(&mailbox->ack_seq,__ATOMIC_ACQUIRE)) {
  /* We acquired the gate lock, but the outstanding request predates us.
   * Release only our lock; do not alter the pending request or its sequence. */
  __atomic_store_n(&mailbox->send_lock,0u,__ATOMIC_RELEASE);
  return NUSANTARA_ARM64_SMP_IPI_MAILBOX_BUSY;
 }
 result=NUSANTARA_ARM64_SMP_IPI_SEND_FAILED;
 if(nusantara_arm64_ipi_send_tracked(mailbox,message,sgi,transport,publish,
      publish_context,&sequence)!=NUSANTARA_ARM64_IPI_OK)
  return result;
 if(nusantara_arm64_ipi_wait_ack(mailbox,sequence,poll_limit)!=NUSANTARA_ARM64_IPI_OK)
  return NUSANTARA_ARM64_SMP_IPI_ACK_TIMEOUT;
 *acknowledged_sequence=sequence;
 __atomic_store_n(&mailbox->send_lock,0u,__ATOMIC_RELEASE);
 return NUSANTARA_ARM64_SMP_IPI_ACKNOWLEDGED;
}
