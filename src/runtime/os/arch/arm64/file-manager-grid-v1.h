/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FILE_MANAGER_GRID_V1_H
#define NUSANTARA_ARM64_FILE_MANAGER_GRID_V1_H
#include <stddef.h>
#include <stdint.h>
#include "file-manager-actions-v1.h"
#define NUSANTARA_ARM64_FM_GRID_TILE_WIDTH 144u
#define NUSANTARA_ARM64_FM_GRID_TILE_HEIGHT 104u
#define NUSANTARA_ARM64_FM_GRID_GAP 16u
#define NUSANTARA_ARM64_FM_GRID_PADDING 16u
typedef struct nusantara_arm64_fm_grid_cell {
 size_t item_index;
 int32_t x,y;
 uint32_t width,height;
} nusantara_arm64_fm_grid_cell_t;
typedef struct nusantara_arm64_fm_grid_layout {
 uint32_t columns,visible_rows,total_rows;
 size_t first_item,visible_count,total_items;
 uint32_t content_width,content_height;
} nusantara_arm64_fm_grid_layout_t;
typedef enum nusantara_arm64_fm_grid_status {
 NUSANTARA_ARM64_FM_GRID_OK=0,
 NUSANTARA_ARM64_FM_GRID_INVALID_ARGUMENT,
 NUSANTARA_ARM64_FM_GRID_OUT_OF_RANGE
} nusantara_arm64_fm_grid_status_t;
/* viewport is window-local content area. first_item is a row-aligned scroll
 * offset; no hard-coded six-item limit. */
nusantara_arm64_fm_grid_status_t nusantara_arm64_fm_grid_layout_build_v1(
 uint32_t content_width,uint32_t content_height,size_t total_items,
 size_t first_item,nusantara_arm64_fm_grid_layout_t *out);
nusantara_arm64_fm_grid_status_t nusantara_arm64_fm_grid_cell_at_v1(
 const nusantara_arm64_fm_grid_layout_t *layout,size_t visible_index,
 nusantara_arm64_fm_grid_cell_t *out);
nusantara_arm64_fm_grid_status_t nusantara_arm64_fm_grid_hit_test_v1(
 const nusantara_arm64_fm_grid_layout_t *layout,int32_t x,int32_t y,
 size_t *item_index);
#endif
