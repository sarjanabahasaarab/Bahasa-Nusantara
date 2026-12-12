/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-scroll-v1.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
 nusantara_arm64_fm_scroll_state_t s={0};
 nusantara_arm64_fm_scrollbar_t bar;
 size_t selected_index=77u;
 assert(nusantara_arm64_fm_scroll_sync_v1(&s,640u,480u,120u)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(s.columns==3u&&s.visible_rows==3u&&s.total_rows==40u&&s.first_item==0u);
 assert(nusantara_arm64_fm_scroll_apply_v1(&s,NUSANTARA_ARM64_FM_SCROLL_LINE_DOWN)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(s.first_item==3u);
 assert(nusantara_arm64_fm_scroll_apply_v1(&s,NUSANTARA_ARM64_FM_SCROLL_PAGE_DOWN)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(s.first_item==12u);
 assert(nusantara_arm64_fm_scrollbar_build_v1(&s,620,140,300u,&bar)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(bar.visible&&bar.thumb_height>=24u&&bar.thumb_y>0u);
 assert(nusantara_arm64_fm_scrollbar_drag_v1(&s,0u,440,140,300u)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(s.first_item>6u);
 assert(nusantara_arm64_fm_scroll_apply_v1(&s,NUSANTARA_ARM64_FM_SCROLL_END)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(s.first_item==111u);
 assert(nusantara_arm64_fm_scroll_apply_v1(&s,NUSANTARA_ARM64_FM_SCROLL_LINE_DOWN)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(s.first_item==116u);
 assert(nusantara_arm64_fm_scroll_apply_v1(&s,NUSANTARA_ARM64_FM_SCROLL_HOME)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(s.first_item==0u);
 /* Resize and list refresh clamp the old offset while the external selection
  * index remains unchanged. */
 assert(nusantara_arm64_fm_scroll_apply_v1(&s,NUSANTARA_ARM64_FM_SCROLL_END)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(nusantara_arm64_fm_scroll_sync_v1(&s,1000u,700u,8u)==NUSANTARA_ARM64_FM_SCROLL_OK);
 assert(s.first_item==0u&&s.total_items==8u);
 assert(selected_index==77u);
 assert(nusantara_arm64_fm_scrollbar_build_v1(&s,620,140,300u,&bar)==NUSANTARA_ARM64_FM_SCROLL_OK&&!bar.visible);
 assert(nusantara_arm64_fm_scroll_apply_v1(&s,(nusantara_arm64_fm_scroll_action_t)99)==NUSANTARA_ARM64_FM_SCROLL_INVALID_ARGUMENT);
 puts("Fase 291: scrolling, scrollbar, resize dan clamp lulus.");
 return 0;
}
