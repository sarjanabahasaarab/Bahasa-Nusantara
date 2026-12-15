/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-mount-gate-v1.h"
#include <assert.h>
#include <string.h>
typedef struct bind_probe {int calls;int fail;int detached;} bind_probe_t;
static int bind_stub(nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_interaction_t *i,
 nusantara_arm64_fm_scroll_state_t *s,void *ctx){
 bind_probe_t *p=(bind_probe_t *)ctx;p->calls++;
 if(!c&&!i&&!s){p->detached=1;return 1;}
 if(!c||!i||!s||p->fail)return 0;
 return 1;
}
int main(void){
 nusantara_arm64_fm_mount_gate_t gate={0};
 nusantara_arm64_fm_boot_state_t boot; nusantara_arm64_fm_store_t store,other;
 nusantara_arm64_fm_controller_t controller; nusantara_arm64_fm_interaction_t ui;
 nusantara_arm64_fm_scroll_state_t scroll;uint8_t bitmap[16];bind_probe_t probe={0,0,0};
 memset(&boot,0,sizeof(boot));memset(&store,0,sizeof(store));memset(&other,0,sizeof(other));
 memset(&controller,0,sizeof(controller));memset(&ui,0,sizeof(ui));memset(&scroll,0,sizeof(scroll));
 memset(bitmap,0,sizeof(bitmap));controller.store=&store;ui.controller=&controller;
 boot.device=(nusantara_arm64_fm_storage_device_t *)1;boot.allocator.bitmap=bitmap;
 assert(nusantara_arm64_fm_mount_gate_open_v1(&gate,&boot,&store,&controller,&ui,&scroll,bind_stub,&probe)==NUSANTARA_ARM64_FM_MOUNT_GATE_NOT_MOUNTED);
 boot.mounted=1;
 assert(nusantara_arm64_fm_mount_gate_open_v1(&gate,&boot,&other,&controller,&ui,&scroll,bind_stub,&probe)==NUSANTARA_ARM64_FM_MOUNT_GATE_MODEL_MISMATCH);
 probe.fail=1;
 assert(nusantara_arm64_fm_mount_gate_open_v1(&gate,&boot,&store,&controller,&ui,&scroll,bind_stub,&probe)==NUSANTARA_ARM64_FM_MOUNT_GATE_BIND_FAILED);
 assert(!gate.active);
 probe.fail=0;
 assert(nusantara_arm64_fm_mount_gate_open_v1(&gate,&boot,&store,&controller,&ui,&scroll,bind_stub,&probe)==NUSANTARA_ARM64_FM_MOUNT_GATE_OK);
 assert(gate.active&&probe.calls==2);
 assert(nusantara_arm64_fm_mount_gate_open_v1(&gate,&boot,&store,&controller,&ui,&scroll,bind_stub,&probe)==NUSANTARA_ARM64_FM_MOUNT_GATE_ALREADY_OPEN);
 assert(nusantara_arm64_fm_mount_gate_close_v1(&gate)==NUSANTARA_ARM64_FM_MOUNT_GATE_OK);
 assert(!gate.active&&probe.detached);
 assert(nusantara_arm64_fm_mount_gate_close_v1(&gate)==NUSANTARA_ARM64_FM_MOUNT_GATE_NOT_OPEN);
 return 0;
}
