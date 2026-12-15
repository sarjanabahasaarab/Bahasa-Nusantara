/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-app-lifecycle-v1.h"
#include "desktop-window-renderer-v1.h"
#include <assert.h>
#include <string.h>
static int bind_count;
nusantara_arm64_window_renderer_status_t
nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(
 nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_interaction_t *i,
 nusantara_arm64_fm_scroll_state_t *s){
 if(!c&&!i&&!s){--bind_count;return NUSANTARA_ARM64_WINDOW_RENDERER_OK;}
 if(!c||!i||!s)return NUSANTARA_ARM64_WINDOW_RENDERER_INVALID_ARGUMENT;
 ++bind_count;return NUSANTARA_ARM64_WINDOW_RENDERER_OK;
}
nusantara_arm64_start_menu_status_t
nusantara_arm64_desktop_start_menu_launch_v1(nusantara_arm64_window_manager_v1_t *m,
 nusantara_arm64_start_menu_app_t app,uint32_t workspace,uint32_t *out_id){
 nusantara_arm64_window_config_v1_t cfg={20,20,640,480,320,220,0,0,workspace,NUSANTARA_ARM64_WINDOW_RESIZABLE};
 size_t n;
 if(!m||!out_id||app!=NUSANTARA_ARM64_START_MENU_APP_FILES)
  return NUSANTARA_ARM64_START_MENU_INVALID_ARGUMENT;
 for(n=0;n<NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY;n++)
  if(m->windows[n].id&&m->windows[n].workspace==workspace&&m->windows[n].app_id==NUSANTARA_ARM64_APP_FILES){
   *out_id=m->windows[n].id;return NUSANTARA_ARM64_START_MENU_OK;
  }
 if(nusantara_arm64_window_create_v1(m,&cfg,out_id)!=NUSANTARA_ARM64_WINDOW_OK)
  return NUSANTARA_ARM64_START_MENU_WINDOW_ERROR;
 for(n=0;n<NUSANTARA_ARM64_DESKTOP_WINDOW_CAPACITY;n++)
  if(m->windows[n].id==*out_id){m->windows[n].app_id=NUSANTARA_ARM64_APP_FILES;break;}
 return NUSANTARA_ARM64_START_MENU_OK;
}
int main(void){
 nusantara_arm64_fm_app_lifecycle_v1_t life;
 nusantara_arm64_window_manager_v1_t windows;
 nusantara_arm64_fm_renderer_mount_v1_t renderer;
 nusantara_arm64_fm_boot_state_t boot;
 nusantara_arm64_fm_store_t store;
 nusantara_arm64_fm_controller_t controller;
 nusantara_arm64_fm_interaction_t interaction;
 nusantara_arm64_fm_scroll_state_t scroll;
 uint8_t bitmap[16]={0};uint32_t id=0;
 memset(&life,0,sizeof(life));memset(&renderer,0,sizeof(renderer));memset(&boot,0,sizeof(boot));
 memset(&store,0,sizeof(store));memset(&controller,0,sizeof(controller));
 memset(&interaction,0,sizeof(interaction));memset(&scroll,0,sizeof(scroll));
 assert(nusantara_arm64_window_manager_init_v1(&windows,1280,800)==NUSANTARA_ARM64_WINDOW_OK);
 controller.store=&store;interaction.controller=&controller;
 boot.device=(nusantara_arm64_fm_storage_device_t *)1;boot.allocator.bitmap=bitmap;boot.mounted=1;
 assert(nusantara_arm64_fm_app_lifecycle_open_v1(&life,&windows,0,&renderer,&boot,&store,
  &controller,&interaction,&scroll,&id)==NUSANTARA_ARM64_FM_APP_LIFECYCLE_OK);
 assert(id!=0&&life.active&&renderer.gate.active&&bind_count==1);
 assert(nusantara_arm64_fm_app_lifecycle_open_v1(&life,&windows,0,&renderer,&boot,&store,
  &controller,&interaction,&scroll,&id)==NUSANTARA_ARM64_FM_APP_LIFECYCLE_OK);
 assert(bind_count==1);
 assert(nusantara_arm64_fm_app_lifecycle_close_v1(&life)==NUSANTARA_ARM64_FM_APP_LIFECYCLE_OK);
 assert(!life.active&&!renderer.gate.active&&bind_count==0);
 assert(nusantara_arm64_fm_app_lifecycle_close_v1(&life)==NUSANTARA_ARM64_FM_APP_LIFECYCLE_NOT_OPEN);
 return 0;
}
