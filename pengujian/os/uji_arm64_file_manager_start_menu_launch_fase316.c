/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-start-menu-launch-v1.h"
#include <assert.h>
#include <string.h>
#include "desktop-input-router-v1.h"
#include "desktop-window-renderer-v1.h"
#include "desktop-taskbar-v1.h"
nusantara_arm64_window_renderer_status_t nusantara_arm64_desktop_window_renderer_bind_file_manager_v1(nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_interaction_t *i,nusantara_arm64_fm_scroll_state_t *s){(void)c;(void)i;(void)s;return NUSANTARA_ARM64_WINDOW_RENDERER_OK;}
static int ada_penanda(const nusantara_arm64_desktop_draw_command_t *c,size_t n,int32_t x,int32_t y,uint32_t w,uint32_t h,uint8_t r,uint8_t g,uint8_t b){size_t i;for(i=0u;i<n;i++)if(c[i].kind==NUSANTARA_ARM64_DESKTOP_COMMAND_FILL_RECT&&c[i].x==x&&c[i].y==y&&c[i].width==w&&c[i].height==h&&c[i].red==r&&c[i].green==g&&c[i].blue==b)return 1;return 0;}
int main(void){
 nusantara_arm64_fm_start_menu_launch_v1_t bridge; nusantara_arm64_window_manager_v1_t windows;
 nusantara_arm64_fm_app_lifecycle_v1_t lifecycle; nusantara_arm64_start_menu_app_t selected;
 nusantara_arm64_desktop_input_router_v1_t input; nusantara_arm64_desktop_input_event_v1_t event;
 nusantara_arm64_desktop_draw_command_t draw[NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS];
 size_t processed=0u,draw_count=0u; int logo_hit=0; uint32_t window_id=0u;
 nusantara_arm64_window_config_v1_t window_config;
 assert(strcmp(nusantara_arm64_desktop_taskbar_app_label_v1(NUSANTARA_ARM64_APP_FILES),"BERKAS")==0);
 assert(strcmp(nusantara_arm64_desktop_taskbar_app_label_v1(NUSANTARA_ARM64_APP_BROWSER),"PERAMBAN")==0);
 assert(strcmp(nusantara_arm64_desktop_taskbar_app_label_v1(NUSANTARA_ARM64_APP_EDITOR),"EDITOR")==0);
 assert(strcmp(nusantara_arm64_desktop_taskbar_app_label_v1(NUSANTARA_ARM64_APP_TERMINAL),"TERMINAL")==0);
 assert(strcmp(nusantara_arm64_desktop_taskbar_app_label_v1(NUSANTARA_ARM64_APP_SETTINGS),"SETELAN")==0);
 assert(strcmp(nusantara_arm64_desktop_taskbar_app_label_v1(NUSANTARA_ARM64_APP_UNKNOWN),"APLIKASI")==0);
 memset(&lifecycle,0,sizeof(lifecycle));
 assert(nusantara_arm64_window_manager_init_v1(&windows,1024u,768u)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_fm_start_menu_launch_init_v1(&bridge,1024u,768u,0u,&lifecycle,&windows,0,0,0,0,0,0)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_fm_start_menu_launch_dispatch_v1(&bridge,30,450,&selected)==NUSANTARA_ARM64_START_MENU_NOT_FOUND);
 memset(&window_config,0,sizeof(window_config)); window_config.x=100;window_config.y=100;window_config.width=400u;window_config.height=300u;window_config.min_width=100u;window_config.min_height=100u;window_config.workspace=0u;window_config.flags=NUSANTARA_ARM64_WINDOW_RESIZABLE;
 assert(nusantara_arm64_window_create_v1(&windows,&window_config,&window_id)==NUSANTARA_ARM64_WINDOW_OK);
 windows.windows[0].app_id=NUSANTARA_ARM64_APP_FILES;
 assert(nusantara_arm64_window_minimize_v1(&windows,window_id)==NUSANTARA_ARM64_WINDOW_OK);
 assert(nusantara_arm64_desktop_taskbar_build_v1(&windows,0u,draw,NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&draw_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(ada_penanda(draw,draw_count,128,762,4u,4u,235u,184u,72u));
 assert(ada_penanda(draw,draw_count,60,740,5u,3u,72u,148u,220u));
 assert(ada_penanda(draw,draw_count,60,743,10u,7u,72u,148u,220u));
 assert(ada_penanda(draw,draw_count,62,746,6u,1u,245u,245u,245u));
 assert(nusantara_arm64_fm_start_menu_launch_set_open_v1(&bridge,0)==NUSANTARA_ARM64_START_MENU_OK);
 assert(nusantara_arm64_fm_start_menu_launch_taskbar_hit_test_v1(1024u,768u,368,722,&logo_hit)==NUSANTARA_ARM64_START_MENU_OK); assert(logo_hit==1);
 assert(nusantara_arm64_desktop_input_router_init_v1(&input,0u)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_fm_start_menu_launch_attach_input_v1(&bridge,&input)==NUSANTARA_ARM64_START_MENU_OK);
 memset(&event,0,sizeof(event));event.kind=NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP;event.code=NUSANTARA_ARM64_POINTER_BUTTON_LEFT;event.x=368;event.y=722;
 assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK); assert(processed==1u&&bridge.actions.is_open);
 {
  event.kind=NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_WHEEL;event.code=1u;event.x=100;event.y=740;
  assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
  assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
  event.kind=NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_START;event.y=740;
  assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
  assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
  event.kind=NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_MOVE;event.y=700;
  assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
  assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
  event.kind=NUSANTARA_ARM64_DESKTOP_INPUT_TOUCH_END;
  assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
  assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 }
 event.x=60;event.y=740;
 assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(windows.active_id==window_id); assert(nusantara_arm64_window_get_v1(&windows,window_id)->state==NUSANTARA_ARM64_WINDOW_NORMAL);
 assert(bridge.last_taskbar_window_id==window_id&&bridge.taskbar_activations==1u);
 assert(nusantara_arm64_desktop_taskbar_build_v1(&windows,0u,draw,NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&draw_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
 assert(ada_penanda(draw,draw_count,60,763,140u,2u,72u,148u,220u));
 /* Kapasitas minimum menghitung latar, tiga bagian ikon, indikator, dan glyph. */
 {
  size_t required=4u+NUSANTARA_ARM64_DESKTOP_TASKBAR_LABEL_MAX_COMMANDS+5u;
  nusantara_arm64_desktop_draw_command_t tiny[4u+NUSANTARA_ARM64_DESKTOP_TASKBAR_LABEL_MAX_COMMANDS+4u];
  size_t tiny_count=0u;
  assert(nusantara_arm64_desktop_taskbar_build_v1(&windows,0u,tiny,required-1u,&tiny_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_BUFFER_TOO_SMALL);
 }
 /* Dua jendela: tombol kedua harus tetap di layar dan hit-test memakai geometri identik. */
 {
  uint32_t second_id=0u,activated_id=0u;
  window_config.x=180;window_config.y=120;window_config.width=320u;window_config.height=240u;
  assert(nusantara_arm64_window_create_v1(&windows,&window_config,&second_id)==NUSANTARA_ARM64_WINDOW_OK);
  assert(nusantara_arm64_desktop_taskbar_build_v1(&windows,0u,draw,NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&draw_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
  assert(ada_penanda(draw,draw_count,128,762,4u,4u,235u,184u,72u));
  assert(ada_penanda(draw,draw_count,212,763,140u,2u,72u,148u,220u));
  assert(nusantara_arm64_desktop_taskbar_activate_at_v1(&windows,0u,220,740,&activated_id)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
  assert(activated_id==second_id&&windows.active_id==second_id);
  /* Daftar panjang: gulir ke jendela yang sebelumnya berada di luar layar. */
  {
   nusantara_arm64_desktop_taskbar_scroll_v1_t scroll;
   uint32_t extra_ids[14],scrolled_id=0u;
   size_t j;
   for(j=0u;j<14u;j++) {
    window_config.x=40+(int32_t)(j*8u);window_config.y=80;
    assert(nusantara_arm64_window_create_v1(&windows,&window_config,&extra_ids[j])==NUSANTARA_ARM64_WINDOW_OK);
   }
   assert(nusantara_arm64_desktop_taskbar_scroll_init_v1(&scroll)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
   assert(nusantara_arm64_desktop_taskbar_scroll_by_v1(&scroll,&windows,0u,3)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
   assert(scroll.first_visible==3u&&scroll.visible_count<scroll.total_count);
   int direction=0;
   assert(nusantara_arm64_desktop_taskbar_build_scrolled_v1(&windows,0u,&scroll,draw,NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&draw_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
   assert(draw_count>4u);
   assert(nusantara_arm64_desktop_taskbar_scroll_control_hit_test_v1(&windows,&scroll,990,740,&direction)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK&&direction==-1);
   assert(nusantara_arm64_desktop_taskbar_scroll_control_hit_test_v1(&windows,&scroll,1012,740,&direction)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK&&direction==1);
   assert(nusantara_arm64_desktop_taskbar_scroll_control_hit_test_v1(&windows,&scroll,970,740,&direction)==NUSANTARA_ARM64_DESKTOP_TASKBAR_NOT_FOUND);
   assert(nusantara_arm64_desktop_taskbar_activate_scrolled_at_v1(&windows,0u,&scroll,70,740,&scrolled_id)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
   assert(scrolled_id==extra_ids[1]&&windows.active_id==scrolled_id);
   /* Area aplikasi berhenti sebelum kontrol panah; item terakhir tetap dapat diaktifkan. */
   assert(nusantara_arm64_desktop_taskbar_activate_scrolled_at_v1(&windows,0u,&scroll,940,740,&scrolled_id)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
   assert(scrolled_id==extra_ids[12]&&windows.active_id==scrolled_id);
   assert(nusantara_arm64_desktop_taskbar_scroll_by_v1(&scroll,&windows,0u,100)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
   assert(scroll.first_visible==scroll.total_count-scroll.visible_count);
   assert(nusantara_arm64_desktop_taskbar_scroll_by_v1(&scroll,&windows,0u,-100)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
   assert(scroll.first_visible==0u);
  }
 }
 assert(nusantara_arm64_fm_start_menu_launch_set_open_v1(&bridge,1)==NUSANTARA_ARM64_START_MENU_OK);
 event.x=185;event.y=700; assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK); assert(bridge.actions.is_open);
 event.kind=NUSANTARA_ARM64_DESKTOP_INPUT_KEY_DOWN;event.code=NUSANTARA_ARM64_KEY_ESCAPE;
 assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK); assert(!bridge.actions.is_open);
 assert(nusantara_arm64_fm_start_menu_launch_set_open_v1(&bridge,1)==NUSANTARA_ARM64_START_MENU_OK);
 event.kind=NUSANTARA_ARM64_DESKTOP_INPUT_POINTER_UP;event.x=900;event.y=600;
 assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK); assert(!bridge.actions.is_open);
 assert(nusantara_arm64_fm_start_menu_launch_set_open_v1(&bridge,1)==NUSANTARA_ARM64_START_MENU_OK);
 event.x=30;event.y=450;
 assert(nusantara_arm64_desktop_input_enqueue_v1(&input,&event)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(nusantara_arm64_desktop_input_process_v1(&input,&windows,1u,&processed)==NUSANTARA_ARM64_DESKTOP_INPUT_OK);
 assert(processed==1u&&bridge.last_dispatch_status==NUSANTARA_ARM64_START_MENU_WINDOW_ERROR);
 assert(bridge.launch_failures==1u&&bridge.actions.is_open); assert(bridge.files_launches==0u&&bridge.last_window_id==0u);
 {
  nusantara_arm64_window_manager_v1_t small_windows;
  nusantara_arm64_desktop_taskbar_scroll_v1_t small_scroll;
  uint32_t small_id=0u;
  assert(nusantara_arm64_window_manager_init_v1(&small_windows,40u,100u)==NUSANTARA_ARM64_WINDOW_OK);
  window_config.x=0;window_config.y=0;window_config.width=20u;window_config.height=20u;
  window_config.min_width=1u;window_config.min_height=1u;
  assert(nusantara_arm64_window_create_v1(&small_windows,&window_config,&small_id)==NUSANTARA_ARM64_WINDOW_OK);
  assert(nusantara_arm64_desktop_taskbar_scroll_init_v1(&small_scroll)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
  assert(nusantara_arm64_desktop_taskbar_build_scrolled_v1(&small_windows,0u,&small_scroll,draw,NUSANTARA_ARM64_DESKTOP_TASKBAR_MAX_COMMANDS,&draw_count)==NUSANTARA_ARM64_DESKTOP_TASKBAR_OK);
  assert(draw_count>=1u&&draw[0].width==40u);
  assert(draw[0].x==0);
 }
 return 0;
}
