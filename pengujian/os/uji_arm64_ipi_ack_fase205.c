/* SPDX-License-Identifier: Apache-2.0 */
#include "ipi.h"
#include <stdint.h>
#include <stdio.h>
typedef struct probe {unsigned publishes,sgis,handled;int fail;} probe_t;
static int pub(void*c,const nusantara_arm64_ipi_mailbox_t*m){probe_t*p=c;++p->publishes;return m->ready==1u;}
static void wr(void*c,uint64_t v){(void)v;++((probe_t*)c)->sgis;}
static void isb(void*c){(void)c;}
static int handle(void*c,uint32_t m){probe_t*p=c;if(p->fail||m>NUSANTARA_ARM64_IPI_CPU_STOP)return 0;++p->handled;return 1;}
#define C(x) do{if(!(x)){fprintf(stderr,"Phase 205 FAIL line %d\n",__LINE__);return 1;}}while(0)
int main(void){_Alignas(64)static nusantara_arm64_ipi_mailbox_t m;probe_t p={0};uint64_t seq=0;
 const nusantara_gicv3_sgi_transport_t t={&p,wr,isb};nusantara_arm64_ipi_dispatch_t d={&m,2u,&p,handle};
 C(nusantara_arm64_ipi_mailbox_init(&m,1u,UINT64_C(0x102))==NUSANTARA_ARM64_IPI_OK);
 C(nusantara_arm64_ipi_send_tracked(&m,NUSANTARA_ARM64_IPI_RESCHEDULE,2u,&t,pub,&p,&seq)==NUSANTARA_ARM64_IPI_OK);
 C(seq==1u&&p.publishes==1u&&p.sgis==1u);
 C(nusantara_arm64_ipi_wait_ack(&m,seq,2u)==NUSANTARA_ARM64_IPI_ACK_TIMEOUT);
 C(nusantara_arm64_ipi_handle_sgi(&d,2u)==1&&p.handled==1u);
 C(nusantara_arm64_ipi_wait_ack(&m,seq,2u)==NUSANTARA_ARM64_IPI_OK);
 C(nusantara_arm64_ipi_wait_ack(&m,seq,0u)==NUSANTARA_ARM64_IPI_INVALID_ARGUMENT);
 C(nusantara_arm64_ipi_send_tracked(&m,NUSANTARA_ARM64_IPI_CALL_FUNCTION,2u,&t,pub,&p,&seq)==NUSANTARA_ARM64_IPI_OK);
 p.fail=1;C(nusantara_arm64_ipi_handle_sgi(&d,2u)==0);
 C(nusantara_arm64_ipi_wait_ack(&m,seq,2u)==NUSANTARA_ARM64_IPI_ACK_TIMEOUT);
 C(nusantara_arm64_ipi_take_pending(&m)==(UINT64_C(1)<<NUSANTARA_ARM64_IPI_CALL_FUNCTION));
 puts("Phase 205 IPI acknowledgement: PASS");return 0;}
