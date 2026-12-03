/* SPDX-License-Identifier: Apache-2.0 */
#include "smp-ipi.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>
typedef struct probe {
 nusantara_arm64_ipi_dispatch_t *dispatch;
 nusantara_arm64_secondary_boot_t *boot;
 nusantara_gicv3_t *gic;
 nusantara_arm64_ipi_mailbox_t *mailbox;
 const nusantara_gicv3_sgi_transport_t *transport;
 unsigned writes;
 int publish_ok;
 int handle_ok;
 int attempt_nested;
 nusantara_arm64_smp_ipi_status_t nested_status;
} probe_t;
static int publish(void *ctx,const nusantara_arm64_ipi_mailbox_t *m){
 probe_t*p=ctx;(void)m;
 if(p->attempt_nested){
  uint64_t nested_ack=0u;
  p->nested_status=nusantara_arm64_smp_ipi_send_online(p->boot,p->gic,p->mailbox,
   NUSANTARA_ARM64_IPI_RESCHEDULE,1u,p->transport,publish,p,4u,&nested_ack);
 }
 return p->publish_ok;
}
static void write_sgi(void *ctx,uint64_t value){probe_t*p=ctx;(void)value;++p->writes;if(p->handle_ok)(void)nusantara_arm64_ipi_handle_sgi(p->dispatch,1u);}
static void isb(void *ctx){(void)ctx;}
static int message(void *ctx,uint32_t id){(void)ctx;return id==NUSANTARA_ARM64_IPI_RESCHEDULE;}
#define CHECK(x) do{if(!(x)){fprintf(stderr,"Phase 206 FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void){
 _Alignas(64) static nusantara_arm64_ipi_mailbox_t mailbox;
 _Alignas(64) static nusantara_arm64_secondary_boot_t boot;
 _Alignas(16) static nusantara_arm64_percpu_t percpu;
 nusantara_gicv3_t gic={0}; nusantara_arm64_ipi_dispatch_t dispatch={&mailbox,1u,0,message};
 probe_t p={&dispatch,&boot,&gic,&mailbox,0,0u,1,1,1,NUSANTARA_ARM64_SMP_IPI_ACKNOWLEDGED};
 uint64_t ack=0u;
 const nusantara_gicv3_sgi_transport_t transport={&p,write_sgi,isb};
 p.transport=&transport;
 CHECK(nusantara_arm64_percpu_prepare(&percpu,7u)==NUSANTARA_ARM64_PERCPU_OK);
 CHECK(nusantara_arm64_percpu_bind(&percpu,(void*)1u,(void*)2u,(void*)3u,0x8000u)==NUSANTARA_ARM64_PERCPU_OK);
 CHECK(nusantara_arm64_percpu_mark_ready(&percpu)==NUSANTARA_ARM64_PERCPU_OK);
 CHECK(nusantara_arm64_secondary_prepare(&boot,7u,0x102u,0x9000u,&percpu)==NUSANTARA_ARM64_SECONDARY_PREPARED);
 nusantara_arm64_secondary_bootstrap((uint64_t)(uintptr_t)&boot);
 CHECK(nusantara_arm64_secondary_get_state(&boot)==NUSANTARA_ARM64_SECONDARY_ONLINE);
 CHECK(nusantara_arm64_ipi_mailbox_init(&mailbox,7u,0x102u)==NUSANTARA_ARM64_IPI_OK);
 gic.distributor_ready=1u;gic.redistributor_ready=1u;gic.cpu_interface_ready=1u;gic.redistributor_base=0x080a0000u;
 CHECK(nusantara_arm64_smp_ipi_send_online(&boot,&gic,&mailbox,NUSANTARA_ARM64_IPI_RESCHEDULE,1u,&transport,publish,&p,8u,&ack)==NUSANTARA_ARM64_SMP_IPI_ACKNOWLEDGED);
 CHECK(ack==1u&&p.writes==1u);
 CHECK(p.nested_status==NUSANTARA_ARM64_SMP_IPI_MAILBOX_BUSY);
 /* A stale outstanding request must not strand the gate lock we acquired. */
 __atomic_store_n(&mailbox.ack_seq,0u,__ATOMIC_RELEASE);
 CHECK(nusantara_arm64_smp_ipi_send_online(&boot,&gic,&mailbox,
  NUSANTARA_ARM64_IPI_RESCHEDULE,1u,&transport,publish,&p,2u,&ack)==
  NUSANTARA_ARM64_SMP_IPI_MAILBOX_BUSY);
 CHECK(__atomic_load_n(&mailbox.send_lock,__ATOMIC_ACQUIRE)==0u);
 CHECK(p.writes==1u);
 __atomic_store_n(&mailbox.ack_seq,1u,__ATOMIC_RELEASE);
 p.attempt_nested=0;p.handle_ok=0;ack=99u;
 CHECK(nusantara_arm64_smp_ipi_send_online(&boot,&gic,&mailbox,NUSANTARA_ARM64_IPI_RESCHEDULE,1u,&transport,publish,&p,2u,&ack)==NUSANTARA_ARM64_SMP_IPI_ACK_TIMEOUT);
 CHECK(ack==0u);
 CHECK(nusantara_arm64_smp_ipi_send_online(&boot,&gic,&mailbox,NUSANTARA_ARM64_IPI_RESCHEDULE,1u,&transport,publish,&p,2u,&ack)==NUSANTARA_ARM64_SMP_IPI_MAILBOX_BUSY);
 gic.cpu_interface_ready=0u;
 CHECK(nusantara_arm64_smp_ipi_send_online(&boot,&gic,&mailbox,NUSANTARA_ARM64_IPI_RESCHEDULE,1u,&transport,publish,&p,2u,&ack)==NUSANTARA_ARM64_SMP_IPI_GIC_NOT_READY);
 puts("Phase 206 SMP online IPI gate: PASS");return 0;
}
