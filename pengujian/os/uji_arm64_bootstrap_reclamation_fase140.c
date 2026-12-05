/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdalign.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "process-scheduler.h"

#define FRAME_COUNT 32u
#define LIFETIMES 70u
static alignas(4096) uint8_t frame_pool[FRAME_COUNT][NUSANTARA_ARM64_PAGE_SIZE];
static uint8_t frame_used[FRAME_COUNT];
static uint64_t allocation_count, release_count, installed_root;

static int frame_allocate(void *context,uint64_t *physical,uint64_t **alias) {
    size_t i;(void)context;
    if(!physical||!alias)return 0;
    for(i=0;i<FRAME_COUNT;i++)if(!frame_used[i]){
        frame_used[i]=1u;
        memset(frame_pool[i],0,sizeof(frame_pool[i]));
        *physical=UINT64_C(0x100000)+(uint64_t)i*NUSANTARA_ARM64_PAGE_SIZE;
        *alias=(uint64_t *)(void *)frame_pool[i];
        ++allocation_count;
        return 1;
    }
    return 0;
}
static int frame_resolve(void *context,uint64_t physical,uint64_t **alias) {
    size_t i;(void)context;
    if(!alias||physical<UINT64_C(0x100000)||
       ((physical-UINT64_C(0x100000))&(NUSANTARA_ARM64_PAGE_SIZE-1u)))return 0;
    i=(size_t)((physical-UINT64_C(0x100000))/NUSANTARA_ARM64_PAGE_SIZE);
    if(i>=FRAME_COUNT||!frame_used[i])return 0;
    *alias=(uint64_t *)(void *)frame_pool[i];
    return 1;
}
static void frame_release(void *context,uint64_t physical) {
    size_t i;(void)context;
    assert(physical>=UINT64_C(0x100000));
    assert(((physical-UINT64_C(0x100000))&(NUSANTARA_ARM64_PAGE_SIZE-1u))==0u);
    i=(size_t)((physical-UINT64_C(0x100000))/NUSANTARA_ARM64_PAGE_SIZE);
    assert(i<FRAME_COUNT&&frame_used[i]);
    frame_used[i]=0u;
    ++release_count;
}
static int install_root(void *context,uint64_t root) {
    (void)context;if(!root||(root&(NUSANTARA_ARM64_PAGE_SIZE-1u)))return 0;
    installed_root=root;return 1;
}
static size_t live_frames(void) {
    size_t i,n=0u;for(i=0;i<FRAME_COUNT;i++)if(frame_used[i])++n;return n;
}

/* Link the production bootstrap translation unit; these unrelated creation
 * dependencies are stubbed because this contract test targets destruction. */
nusantara_arm64_elf64_load_status_t nusantara_arm64_elf64_load(
    nusantara_arm64_address_space_manager_t *manager,
    nusantara_arm64_address_space_t *space, uint64_t id,
    const uint8_t *bytes, size_t length, uint64_t *entry) {
    (void)manager;(void)space;(void)id;(void)bytes;(void)length;(void)entry;
    return NUSANTARA_ARM64_ELF64_LOAD_INVALID_IMAGE;
}
int nusantara_arm64_exception_user_context_prepare(
    nusantara_arm64_exception_frame_t **frame, void *stack, size_t stack_size,
    uintptr_t entry, uintptr_t stack_top, uintptr_t argument, uintptr_t trampoline) {
    (void)frame;(void)stack;(void)stack_size;(void)entry;(void)stack_top;
    (void)argument;(void)trampoline;
    return 0;
}

int main(void) {
    const nusantara_arm64_address_space_ops_t ops={
        frame_allocate,frame_resolve,frame_release,install_root
    };
    nusantara_os_scheduler_t scheduler;
    nusantara_arm64_address_space_manager_t spaces;
    nusantara_arm64_process_scheduler_t process_scheduler={0};
    nusantara_arm64_address_space_t kernel_space={0};
    uint64_t last_task_id=0u;
    unsigned cycle;

    memset(frame_used,0,sizeof(frame_used));
    allocation_count=release_count=0u;
    nusantara_os_scheduler_init(&scheduler);
    assert(nusantara_arm64_address_space_manager_init(&spaces,&ops,NULL));
    kernel_space.manager=&spaces;kernel_space.id=1u;
    kernel_space.root_physical=UINT64_C(0x900000);
    kernel_space.initialized=1u;kernel_space.kernel_space=1u;
    spaces.spaces[0]=&kernel_space;spaces.count=1u;
    assert(nusantara_arm64_process_scheduler_init(
        &process_scheduler,&scheduler,&spaces,UINT64_C(0x900000))==
        NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);

    for(cycle=0;cycle<LIFETIMES;cycle++) {
        nusantara_arm64_process_bootstrap_t process={0};
        nusantara_arm64_process_task_t binding={0};
        _Alignas(16) nusantara_arm64_exception_frame_t frame;
        nusantara_arm64_exception_frame_t *selected=NULL;
        nusantara_os_task_t *task=NULL;
        uint64_t task_id=0u,owned_frame=0u,borrowed_frame=0u;
        uint64_t *owned_alias=NULL,*borrowed_alias=NULL;
        size_t i;

        assert(spaces.count==1u&&spaces.spaces[0]==&kernel_space&&spaces.active==NULL&&live_frames()==0u);
        process.process_id = (uint64_t)cycle + 1u;
        assert(nusantara_arm64_address_space_create(
            &spaces,&process.address_space,(uint64_t)cycle+2u)==NUSANTARA_ARM64_AS_OK);
        assert(frame_allocate(NULL,&owned_frame,&owned_alias)&&owned_alias!=NULL);
        assert(frame_resolve(NULL,owned_frame,&owned_alias)&&owned_alias!=NULL);
        assert(frame_allocate(NULL,&borrowed_frame,&borrowed_alias)&&borrowed_alias!=NULL);
        assert(nusantara_arm64_address_space_map_user(
            &spaces,&process.address_space,UINT64_C(0x400000),owned_frame,
            NUSANTARA_ARM64_PAGE_USER_RW,0,1)==NUSANTARA_ARM64_AS_OK);
        assert(nusantara_arm64_address_space_map_user(
            &spaces,&process.address_space,UINT64_C(0x401000),borrowed_frame,
            NUSANTARA_ARM64_PAGE_USER_RW,0,0)==NUSANTARA_ARM64_AS_OK);
        process.initial_frame=&frame;
        process.initialized=1u;

        assert(nusantara_os_scheduler_add(
            &scheduler,(uintptr_t)&frame,NULL,1u,&task_id)==NUSANTARA_OS_SCHEDULER_OK);
        assert(task_id>last_task_id);last_task_id=task_id;
        for(i=0;i<NUSANTARA_OS_SCHEDULER_MAX_TASKS;i++)
            if(scheduler.tasks[i].id==task_id)task=&scheduler.tasks[i];
        assert(task!=NULL);
        assert(nusantara_arm64_process_scheduler_attach(
            &process_scheduler,task,&binding,&process)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);
        assert(nusantara_arm64_process_scheduler_start(
            &process_scheduler,&selected)==NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);
        assert(selected==&frame&&spaces.active==&process.address_space);
        assert(installed_root==process.address_space.root_physical);

        assert(nusantara_arm64_process_scheduler_exit(
            &process_scheduler,&frame,(int64_t)cycle,&selected)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_NO_RUNNABLE);
        assert(selected==NULL&&spaces.active==NULL);
        assert(installed_root==UINT64_C(0x900000));

        assert(nusantara_os_scheduler_acknowledge_idle(&scheduler,task_id)==NUSANTARA_OS_SCHEDULER_OK);

        /* Reaping while active is rejected and must release no frames. */
        spaces.active=&process.address_space;
        {
            uint64_t before=release_count;
            assert(nusantara_arm64_process_scheduler_reap(&process_scheduler,task_id)==
                NUSANTARA_ARM64_PROCESS_SCHEDULER_INVALID_STATE);
            assert(release_count==before&&live_frames()>0u);
        }
        spaces.active=NULL;

        assert(nusantara_arm64_process_scheduler_reap(&process_scheduler,task_id)==
            NUSANTARA_ARM64_PROCESS_SCHEDULER_OK);
        assert(spaces.count==1u&&spaces.spaces[0]==&kernel_space&&spaces.active==NULL);
        assert(scheduler.count==0u);
        assert(nusantara_os_scheduler_find(&scheduler,task_id)==NULL);
        /* Owned user frame and all page-table frames are gone; borrowed frame remains. */
        assert(live_frames()==1u);
        assert(frame_resolve(NULL,borrowed_frame,&borrowed_alias));
        assert(!frame_resolve(NULL,owned_frame,&owned_alias));
        frame_release(NULL,borrowed_frame);
        assert(live_frames()==0u);
        assert(allocation_count==release_count);
    }

    assert(allocation_count==release_count);
    assert(live_frames()==0u);
    printf("Phase 140: production bootstrap destroy reclaimed %u process lifecycles and %llu/%llu frames; borrowed frames preserved: PASS\n",
        LIFETIMES,(unsigned long long)release_count,(unsigned long long)allocation_count);
    return 0;
}
