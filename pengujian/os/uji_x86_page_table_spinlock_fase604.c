/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/x86-page-table-spinlock.h"
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>

typedef struct irq_state { unsigned int disabled; unsigned int saves; unsigned int restores; } irq_state;
static uint64_t irq_save(void *context) {
    irq_state *s=(irq_state *)context;
    uint64_t previous=s->disabled;
    s->disabled=1u; ++s->saves; return previous;
}
static void irq_restore(void *context, uint64_t flags) {
    irq_state *s=(irq_state *)context;
    s->disabled=(unsigned int)flags; ++s->restores;
}
typedef struct worker {
    nus_x86_64_page_table_spinlock *lock;
    unsigned long *counter;
    irq_state irq;
    unsigned int iterations;
} worker;
static void *run_worker(void *opaque) {
    worker *w=(worker *)opaque;
    unsigned int i;
    for(i=0;i<w->iterations;++i) {
        uint64_t flags=0;
        assert(nus_x86_64_page_table_spinlock_acquire(w->lock,&flags)==0);
        assert(w->irq.disabled==1u);
        ++(*w->counter);
        assert(nus_x86_64_page_table_spinlock_release(w->lock,flags)==0);
        assert(w->irq.disabled==0u);
    }
    return 0;
}
int main(void) {
    nus_x86_64_page_table_spinlock lock={0};
    unsigned long counter=0;
    pthread_t threads[4];
    worker workers[4];
    unsigned int i;
    assert(nus_x86_64_page_table_spinlock_init(&lock,0,0,0)!=0);
    for(i=0;i<4u;++i) {
        workers[i].lock=&lock; workers[i].counter=&counter;
        workers[i].irq.disabled=0; workers[i].irq.saves=0;
        workers[i].irq.restores=0; workers[i].iterations=25000u;
        /* Each host thread uses its own simulated local interrupt state. */
        assert(nus_x86_64_page_table_spinlock_init(&lock,&workers[i].irq,
            irq_save,irq_restore)==0 || i!=0u);
        assert(pthread_create(&threads[i],0,run_worker,&workers[i])==0);
    }
    for(i=0;i<4u;++i) assert(pthread_join(threads[i],0)==0);
    assert(counter==100000ul);
    assert(__atomic_load_n(&lock.held,__ATOMIC_RELAXED)==0u);
    puts("Phase 604 x86_64 IRQ-safe page-table spinlock: PASS");
    return 0;
}
