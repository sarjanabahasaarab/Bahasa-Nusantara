/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "process-scheduler.h"

static int fail_destroy;
static unsigned destroy_calls;
nusantara_arm64_address_space_status_t
nusantara_arm64_process_bootstrap_destroy(
    nusantara_arm64_address_space_manager_t *manager,
    nusantara_arm64_process_bootstrap_t *process) {
    size_t i;
    ++destroy_calls;
    if (fail_destroy) return NUSANTARA_ARM64_AS_OUT_OF_MEMORY;
    for (i=0;i<manager->count;i++) {
        if (manager->spaces[i]==&process->address_space) {
            size_t j;
            for (j=i+1;j<manager->count;j++) manager->spaces[j-1]=manager->spaces[j];
            manager->spaces[--manager->count]=NULL;
            break;
        }
    }
    process->address_space.initialized=0u;
    process->initialized=0u;
    process->initial_frame=NULL;
    return NUSANTARA_ARM64_AS_OK;
}

static uint64_t active_root;
static int install_root(void *ctx,uint64_t root) {
    (void)ctx; active_root=root; return 1;
}
static int allocate_page(void *ctx,uint64_t *pa,uint64_t **alias) {
    (void)ctx;(void)pa;(void)alias;return 0;
}
static int resolve_page(void *ctx,uint64_t pa,uint64_t **alias) {
    (void)ctx;(void)pa;(void)alias;return 0;
}
static void release_page(void *ctx,uint64_t pa) {(void)ctx;(void)pa;}

int main(void) {
    enum { LIFETIMES=130 };
    nusantara_os_scheduler_t scheduler;
    nusantara_arm64_address_space_manager_t spaces;
    nusantara_arm64_address_space_ops_t ops={
        allocate_page,resolve_page,release_page,install_root
    };
    nusantara_arm64_process_scheduler_t process_scheduler={0};
    nusantara_arm64_address_space_t kernel_space={0};
    uint64_t previous_id=0u;
    unsigned i;

    nusantara_os_scheduler_init(&scheduler);
    assert(nusantara_arm64_address_space_manager_init(&spaces,&ops,NULL));
    kernel_space.manager=&spaces;
    kernel_space.id=UINT64_C(0x4b45524e454c);
    kernel_space.root_physical=0x9000u;
    kernel_space.initialized=1u;
    kernel_space.kernel_space=1u;
    spaces.spaces[0]=&kernel_space;
    spaces.count=1u;
    assert(nusantara_arm64_process_scheduler_init(
        &process_scheduler,&scheduler,&spaces,0x9000u)==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);

    for (i=0;i<LIFETIMES;i++) {
        nusantara_arm64_process_bootstrap_t process={0};
        nusantara_arm64_process_task_t binding={0};
        _Alignas(16) nusantara_arm64_exception_frame_t frame;
        nusantara_arm64_exception_frame_t *selected=NULL;
        nusantara_os_task_t *task=NULL;
        uint64_t id=0u;
        size_t slot;

        process.address_space.manager=&spaces;
        process.address_space.id=(uint64_t)i+1u;
        process.address_space.root_physical=0x100000u+((uint64_t)i*0x1000u);
        process.address_space.initialized=1u;
        process.initial_frame=&frame;
        process.initialized=1u;
        assert(spaces.count==1u && spaces.spaces[0]==&kernel_space);
        spaces.spaces[1]=&process.address_space;
        spaces.count=2u;

        assert(nusantara_os_scheduler_add(
            &scheduler,(uintptr_t)&frame,NULL,1u,&id)==NUSANTARA_OS_SCHEDULER_OK);
        assert(id>previous_id);
        previous_id=id;
        for (slot=0;slot<NUSANTARA_OS_SCHEDULER_MAX_TASKS;slot++)
            if (scheduler.tasks[slot].id==id) task=&scheduler.tasks[slot];
        assert(task!=NULL);
        assert(nusantara_arm64_process_scheduler_attach(
            &process_scheduler,task,&binding,&process)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);

        /* A live process cannot be reaped before exit. */
        assert(nusantara_arm64_process_scheduler_reap(&process_scheduler,id)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
        assert(binding.attached && binding.process==&process);

        assert(nusantara_arm64_process_scheduler_start(
            &process_scheduler,&selected)==NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);
        assert(selected==&frame && spaces.active==&process.address_space);
        assert(active_root==process.address_space.root_physical);

        assert(nusantara_arm64_process_scheduler_exit(
            &process_scheduler,&frame,(int64_t)i,&selected)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_NO_RUNNABLE);
        assert(selected==NULL);
        assert(spaces.active==NULL && active_root==0x9000u);
        assert(scheduler.count==0u);
        assert(nusantara_os_scheduler_find(&scheduler,id)!=NULL);

        assert(nusantara_os_scheduler_acknowledge_idle(&scheduler,id)==NUSANTARA_OS_SCHEDULER_OK);

        /* Refuse destruction while the process page tables are active. */
        spaces.active=&process.address_space;
        assert(nusantara_arm64_process_scheduler_reap(&process_scheduler,id)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
        assert(binding.attached && binding.process==&process);
        spaces.active=NULL;

        /* A failed destroy must leave the binding retryable and untouched. */
        fail_destroy=1;
        assert(nusantara_arm64_process_scheduler_reap(&process_scheduler,id)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_ADDRESS_SPACE_FAILURE);
        assert(binding.attached && binding.exited && binding.process==&process);
        assert(task->architecture_context==&binding);
        fail_destroy=0;

        assert(nusantara_arm64_process_scheduler_reap(&process_scheduler,id)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);
        assert(!binding.attached && !binding.exited && binding.process==NULL);
        assert(task->architecture_context==NULL && task->saved_stack_pointer==0u);
        assert(process.initialized==0u && !process.address_space.initialized);
        assert(spaces.count==1u && spaces.spaces[0]==&kernel_space &&
               spaces.active==NULL);
        assert(nusantara_os_scheduler_find(&scheduler,id)==NULL);
        assert(scheduler.count==0u);
    }

    assert(destroy_calls==LIFETIMES*2u);
    puts("Phase 138: 130 process lifecycles, active-space guard, destroy retry, and slot reuse: PASS");
    return 0;
}
