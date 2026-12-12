/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-window-geometry-v1.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
int main(void) {
 nusantara_arm64_fm_window_viewport_v1_t v={{100,80,800u,600u},8u,32u,8u,8u};
 nusantara_arm64_fm_rect_v1_t s,d;int32_t x=-1,y=-1;
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,108,112,&x,&y)==NUSANTARA_ARM64_FM_GEOMETRY_OK&&x==0&&y==0);
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,899,671,&x,&y)==NUSANTARA_ARM64_FM_GEOMETRY_OK&&x==791&&y==559);
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,107,112,&x,&y)==NUSANTARA_ARM64_FM_GEOMETRY_OUTSIDE_CONTENT);
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,108,111,&x,&y)==NUSANTARA_ARM64_FM_GEOMETRY_OUTSIDE_CONTENT);
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,900,671,&x,&y)==NUSANTARA_ARM64_FM_GEOMETRY_OUTSIDE_CONTENT);
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,108,672,&x,&y)==NUSANTARA_ARM64_FM_GEOMETRY_OUTSIDE_CONTENT);
 s=(nusantara_arm64_fm_rect_v1_t){90,100,40u,30u};
 assert(nusantara_arm64_fm_window_clip_rect_v1(&v,&s,&d)==NUSANTARA_ARM64_FM_GEOMETRY_OK&&d.x==0&&d.y==0&&d.width==22u&&d.height==18u);
 s=(nusantara_arm64_fm_rect_v1_t){0,0,10u,10u};
 assert(nusantara_arm64_fm_window_clip_rect_v1(&v,&s,&d)==NUSANTARA_ARM64_FM_GEOMETRY_EMPTY_INTERSECTION);
 v.inset_left=800u;
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,108,112,&x,&y)==NUSANTARA_ARM64_FM_GEOMETRY_INVALID_ARGUMENT);
 v=(nusantara_arm64_fm_window_viewport_v1_t){{INT_MAX-4,0,16u,20u},0u,0u,0u,0u};
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,INT_MAX-4,0,&x,&y)==NUSANTARA_ARM64_FM_GEOMETRY_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_window_map_pointer_v1(&v,0,0,0,&y)==NUSANTARA_ARM64_FM_GEOMETRY_INVALID_ARGUMENT);
 puts("Fase 287: seluruh pengujian geometri jendela lulus.");return 0;
}
