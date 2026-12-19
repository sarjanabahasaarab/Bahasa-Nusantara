/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/x86_64/x86-page-table-spinlock.h"
#include <assert.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
typedef struct irq_state { unsigned int disabled,saves,restores; } irq_state;
static _Thread_local irq_state local_irq;
static uint64_t irq_save(void *context) {
    uint64_t old; (void)context; old=local_irq.disabled;
    local_irq.disabled=1u; ++local_irq.saves; return old;
}
static void irq_restore(void *context,uint64_t flags) {
    (void)context; local_irq.disabled=(unsigned int)flags; ++local_irq.restores;
}
typedef struct worker { nus_x86_64_page_table_spinlock *lock; unsigned long *counter; unsigned int iterations; } worker;
static void *run_worker(void *opaque) {
    worker *w=(worker *)opaque; unsigned int i;
    for(i=0;i<w->iterations;++i) {
        uint64_t flags=0;
        assert(nus_x86_64_page_table_spinlock_acquire(w->lock,&flags)==0);
        assert(local_irq.disabled==1u); ++(*w->counter);
        assert(nus_x86_64_page_table_spinlock_release(w->lock,flags)==0);
        assert(local_irq.disabled==0u);
    }
    assert(local_irq.saves==w->iterations && local_irq.restores==w->iterations);
    return 0;
}
int main(void) {
    nus_x86_64_page_table_spinlock lock={0}; unsigned long counter=0;
    pthread_t threads[4]; worker workers[4]; unsigned int i;
    assert(nus_x86_64_page_table_spinlock_init(&lock,0,0,0)!=0);
    assert(nus_x86_64_page_table_spinlock_init(&lock,0,irq_save,irq_restore)==0);
    for(i=0;i<4u;++i) {
        workers[i].lock=&lock; workers[i].counter=&counter; workers[i].iterations=25000u;
        assert(pthread_create(&threads[i],0,run_worker,&workers[i])==0);
    }
    for(i=0;i<4u;++i) assert(pthread_join(threads[i],0)==0);
    assert(counter==100000ul);
    assert(__atomic_load_n(&lock.held,__ATOMIC_RELAXED)==0u);
    puts("Phase 604 x86_64 IRQ-safe page-table spinlock: PASS");
    return 0;
}
