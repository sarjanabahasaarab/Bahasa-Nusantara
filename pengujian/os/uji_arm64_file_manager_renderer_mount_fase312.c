/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-renderer-mount-v1.h"
#include "desktop-window-renderer-v1.h"
#include <assert.h>
#include <string.h>
static int calls;static int detached;
nusantara_arm64_window_renderer_status_t
nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(
 nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_interaction_t *i,
 nusantara_arm64_fm_scroll_state_t *s){
 calls++;if(!c&&!i&&!s){detached=1;return NUSANTARA_ARM64_WINDOW_RENDERER_OK;}
 if(!c||!i||!s)return NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_ARGUMENT;
 return NUSANTARA_ARM64_WINDOW_RENDERER_OK;
}
int main(void){
 nusantara_arm64_fm_renderer_mount_v1_t runtime;
 nusantara_arm64_fm_boot_state_t boot;nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_scroll_state_t scroll;uint8_t bitmap[16];
 memset(&runtime,0,sizeof(runtime));memset(&boot,0,sizeof(boot));memset(&store,0,sizeof(store));
 memset(&controller,0,sizeof(controller));memset(&interaction,0,sizeof(interaction));
 memset(&scroll,0,sizeof(scroll));memset(bitmap,0,sizeof(bitmap));
 controller.store=&store;interaction.controller=&controller;boot.device=(nusantara_arm64_fm_storage_device_t *)1;
 boot.allocator.bitmap=bitmap;
 assert(nusantara_arm64_fm_renderer_mount_open_v1(&runtime,&boot,&store,&controller,&interaction,&scroll)==NUSANTARA_ARM64_FM_MOUNT_GATE_NOT_MOUNTED);
 boot.mounted=1;
 assert(nusantara_arm64_fm_renderer_mount_open_v1(&runtime,&boot,&store,&controller,&interaction,&scroll)==NUSANTARA_ARM64_FM_MOUNT_GATE_OK);
 assert(runtime.gate.active&&calls==1);
 assert(nusantara_arm64_fm_renderer_mount_open_v1(&runtime,&boot,&store,&controller,&interaction,&scroll)==NUSANTARA_ARM64_FM_MOUNT_GATE_ALREADY_OPEN);
 assert(nusantara_arm64_fm_renderer_mount_close_v1(&runtime)==NUSANTARA_ARM64_FM_MOUNT_GATE_OK);
 assert(!runtime.gate.active&&runtime.boot==NULL&&detached&&calls==2);
 assert(nusantara_arm64_fm_renderer_mount_close_v1(&runtime)==NUSANTARA_ARM64_FM_MOUNT_GATE_NOT_OPEN);
 return 0;
}
