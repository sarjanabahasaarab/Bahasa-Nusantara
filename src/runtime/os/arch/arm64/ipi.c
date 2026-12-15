/* SPDX-License-Identifier: Apache-2.0 */
#include "ipi.h"
#include <stddef.h>
_Static_assert(_Alignof(nusantara_arm64_ipi_mailbox_t)>=64u,"IPI mailbox alignment");
_Static_assert(sizeof(nusantara_arm64_ipi_mailbox_t)==64u,"IPI mailbox size");
static int mailbox_valid(const nusantara_arm64_ipi_mailbox_t *m) {
 return m && (((uintptr_t)m&63u)==0u) && m->magic==NUSANTARA_ARM64_IPI_MAILBOX_MAGIC &&
 __atomic_load_n(&m->ready,__ATOMIC_ACQUIRE)==1u &&
 (m->target_mpidr&~NUSANTARA_GICV3_AFFINITY_ROUTE_MASK)==0u;
}
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_mailbox_init(nusantara_arm64_ipi_mailbox_t *m,uint32_t id,uint64_t mpidr) {
 if(!m || (((uintptr_t)m&63u)!=0u) || (mpidr&~NUSANTARA_GICV3_AFFINITY_ROUTE_MASK)!=0u) return NUSANTARA_ARM64_IPI_INVALID_ARGUMENT;
 m->magic=NUSANTARA_ARM64_IPI_MAILBOX_MAGIC; m->logical_id=id; m->target_mpidr=mpidr;
 __atomic_store_n(&m->pending,0u,__ATOMIC_RELAXED); __atomic_store_n(&m->request_seq,0u,__ATOMIC_RELAXED);
 __atomic_store_n(&m->ack_seq,0u,__ATOMIC_RELAXED);
 __atomic_store_n(&m->send_lock,0u,__ATOMIC_RELAXED);
 for(size_t i=0;i<sizeof(m->reserved);++i)m->reserved[i]=0u;
 __atomic_store_n(&m->ready,1u,__ATOMIC_RELEASE); return NUSANTARA_ARM64_IPI_OK;
}
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_send_tracked(nusantara_arm64_ipi_mailbox_t *m,uint32_t msg,uint32_t sgi,const nusantara_gicv3_sgi_transport_t *t,nusantara_arm64_ipi_publish_fn publish,void *ctx,uint64_t *seq) {
 if(!mailbox_valid(m))return NUSANTARA_ARM64_IPI_NOT_INITIALIZED;
 if(msg>=NUSANTARA_ARM64_IPI_MAX_MESSAGE_BITS)return NUSANTARA_ARM64_IPI_INVALID_MESSAGE;
 if(!t||!publish||!seq)return NUSANTARA_ARM64_IPI_INVALID_ARGUMENT;
 __atomic_fetch_or(&m->pending,UINT64_C(1)<<msg,__ATOMIC_RELEASE);
 *seq=__atomic_add_fetch(&m->request_seq,1u,__ATOMIC_RELEASE);
 if(!publish(ctx,m))return NUSANTARA_ARM64_IPI_PUBLISH_FAILED;
 if(nusantara_gicv3_send_sgi(t,m->target_mpidr,sgi)!=NUSANTARA_GICV3_OK)return NUSANTARA_ARM64_IPI_TRANSPORT_FAILED;
 return NUSANTARA_ARM64_IPI_OK;
}
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_send(nusantara_arm64_ipi_mailbox_t *m,uint32_t msg,uint32_t sgi,const nusantara_gicv3_sgi_transport_t *t,nusantara_arm64_ipi_publish_fn p,void *ctx) {
 uint64_t seq=0u; return nusantara_arm64_ipi_send_tracked(m,msg,sgi,t,p,ctx,&seq);
}
nusantara_arm64_ipi_status_t nusantara_arm64_ipi_wait_ack(const nusantara_arm64_ipi_mailbox_t *m,uint64_t seq,uint32_t limit) {
 if(!mailbox_valid(m)||seq==0u||limit==0u)return NUSANTARA_ARM64_IPI_INVALID_ARGUMENT;
 for(uint32_t i=0;i<limit;++i){uint64_t ack=__atomic_load_n(&m->ack_seq,__ATOMIC_ACQUIRE);if((int64_t)(ack-seq)>=0)return NUSANTARA_ARM64_IPI_OK;}
 return NUSANTARA_ARM64_IPI_ACK_TIMEOUT;
}
uint64_t nusantara_arm64_ipi_take_pending(nusantara_arm64_ipi_mailbox_t *m) {
 if (!mailbox_valid(m)) {
  return 0u;
 }
 return __atomic_exchange_n(&m->pending, 0u, __ATOMIC_ACQUIRE);
}
int nusantara_arm64_ipi_handle_sgi(void *ctx,uint32_t intid) {
 nusantara_arm64_ipi_dispatch_t *d=ctx; if(!d||!d->mailbox||!d->handle_message||intid!=d->sgi_intid||intid>NUSANTARA_GICV3_IRQ_SGI_LAST||!mailbox_valid(d->mailbox))return 0;
 uint64_t pending=nusantara_arm64_ipi_take_pending(d->mailbox); if(!pending)return 0;
 uint64_t seq=__atomic_load_n(&d->mailbox->request_seq,__ATOMIC_ACQUIRE),retry=0u; int recognized=0;
 for(uint32_t bit=0;bit<NUSANTARA_ARM64_IPI_MAX_MESSAGE_BITS;++bit){uint64_t mask=UINT64_C(1)<<bit;if(!(pending&mask))continue;
 if(bit>NUSANTARA_ARM64_IPI_CPU_STOP)retry|=mask;else {recognized=1;if(!d->handle_message(d->message_context,bit))retry|=mask;}}
 if(retry)__atomic_fetch_or(&d->mailbox->pending,retry,__ATOMIC_RELEASE);
 else if(recognized)__atomic_store_n(&d->mailbox->ack_seq,seq,__ATOMIC_RELEASE);
 /* A recognized message that requested retry was handled by this SGI;
  * its pending bit is republished above, but the sequence is not ACKed. */
 return recognized;
}
