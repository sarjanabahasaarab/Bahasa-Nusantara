/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FM_WINDOW_GEOMETRY_V1_H
#define NUSANTARA_ARM64_FM_WINDOW_GEOMETRY_V1_H
#include <stdint.h>
typedef struct nusantara_arm64_fm_rect_v1 { int32_t x,y; uint32_t width,height; } nusantara_arm64_fm_rect_v1_t;
typedef struct nusantara_arm64_fm_window_viewport_v1 {
 nusantara_arm64_fm_rect_v1_t window;
 uint32_t inset_left,inset_top,inset_right,inset_bottom;
} nusantara_arm64_fm_window_viewport_v1_t;
typedef enum nusantara_arm64_fm_geometry_status {
 NUSANTARA_ARM64_FM_GEOMETRY_OK=0,
 NUSANTARA_ARM64_FM_GEOMETRY_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_GEOMETRY_OUTSIDE_CONTENT,
 NUSANTARA_ARM64_FM_GEOMETRY_EMPTY_INTERSECTION
} nusantara_arm64_fm_geometry_status_t;
nusantara_arm64_fm_geometry_status_t nusantara_arm64_fm_window_map_pointer_v1(
 const nusantara_arm64_fm_window_viewport_v1_t *,int32_t,int32_t,int32_t *,int32_t *);
nusantara_arm64_fm_geometry_status_t nusantara_arm64_fm_window_clip_rect_v1(
 const nusantara_arm64_fm_window_viewport_v1_t *,const nusantara_arm64_fm_rect_v1_t *,nusantara_arm64_fm_rect_v1_t *);
#endif
