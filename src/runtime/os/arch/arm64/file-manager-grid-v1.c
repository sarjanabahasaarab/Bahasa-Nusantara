/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-grid-v1.h"
#include <limits.h>
static size_t min_size(size_t a,size_t b){return a<b?a:b;}
nusantara_arm64_fm_grid_status_t nusantara_arm64_fm_grid_layout_build_v1(
 uint32_t w,uint32_t h,size_t total,size_t first,nusantara_arm64_fm_grid_layout_t *o) {
 uint32_t usable_w,usable_h,cols,rows;size_t total_rows;
 if(!o||w< NUSANTARA_ARM64_FM_GRID_TILE_WIDTH+2u*NUSANTARA_ARM64_FM_GRID_PADDING||
    h<NUSANTARA_ARM64_FM_GRID_TILE_HEIGHT+2u*NUSANTARA_ARM64_FM_GRID_PADDING)
  return NUSANTARA_ARM64_FM_GRID_INVALID_ARGUMENT;
 usable_w=w-2u*NUSANTARA_ARM64_FM_GRID_PADDING;
 usable_h=h-2u*NUSANTARA_ARM64_FM_GRID_PADDING;
 cols=(usable_w+NUSANTARA_ARM64_FM_GRID_GAP)/(NUSANTARA_ARM64_FM_GRID_TILE_WIDTH+NUSANTARA_ARM64_FM_GRID_GAP);
 if(cols==0u)cols=1u;
 rows=(usable_h+NUSANTARA_ARM64_FM_GRID_GAP)/(NUSANTARA_ARM64_FM_GRID_TILE_HEIGHT+NUSANTARA_ARM64_FM_GRID_GAP);
 if(rows==0u)rows=1u;
 total_rows=total==0u?0u:(total+(size_t)cols-1u)/(size_t)cols;
 if(first>total||(first!=total&&first%(size_t)cols!=0u))return NUSANTARA_ARM64_FM_GRID_OUT_OF_RANGE;
 o->columns=cols;o->visible_rows=rows;o->total_rows=total_rows;
 o->first_item=first;o->total_items=total;o->content_width=w;o->content_height=h;
 o->visible_count=min_size(total-first,(size_t)cols*(size_t)rows);
 return NUSANTARA_ARM64_FM_GRID_OK;
}
nusantara_arm64_fm_grid_status_t nusantara_arm64_fm_grid_cell_at_v1(
 const nusantara_arm64_fm_grid_layout_t *l,size_t vi,nusantara_arm64_fm_grid_cell_t *o) {
 size_t idx;uint32_t col,row;
 if(!l||!o||l->columns==0u||vi>=l->visible_count)return NUSANTARA_ARM64_FM_GRID_INVALID_ARGUMENT;
 idx=l->first_item+vi;col=(uint32_t)(idx%(size_t)l->columns);row=(uint32_t)(idx/(size_t)l->columns)-(uint32_t)(l->first_item/(size_t)l->columns);
 o->item_index=idx;o->x=(int32_t)(NUSANTARA_ARM64_FM_GRID_PADDING+col*(NUSANTARA_ARM64_FM_GRID_TILE_WIDTH+NUSANTARA_ARM64_FM_GRID_GAP));
 o->y=(int32_t)(NUSANTARA_ARM64_FM_GRID_PADDING+row*(NUSANTARA_ARM64_FM_GRID_TILE_HEIGHT+NUSANTARA_ARM64_FM_GRID_GAP));
 o->width=NUSANTARA_ARM64_FM_GRID_TILE_WIDTH;o->height=NUSANTARA_ARM64_FM_GRID_TILE_HEIGHT;
 return NUSANTARA_ARM64_FM_GRID_OK;
}
nusantara_arm64_fm_grid_status_t nusantara_arm64_fm_grid_hit_test_v1(
 const nusantara_arm64_fm_grid_layout_t *l,int32_t x,int32_t y,size_t *index) {
 size_t i;nusantara_arm64_fm_grid_cell_t c;
 if(!l||!index)return NUSANTARA_ARM64_FM_GRID_INVALID_ARGUMENT;
 for(i=0u;i<l->visible_count;i++) {
  if(nusantara_arm64_fm_grid_cell_at_v1(l,i,&c)!=NUSANTARA_ARM64_FM_GRID_OK)continue;
  if(x>=c.x&&y>=c.y&&(int64_t)x<(int64_t)c.x+c.width&&(int64_t)y<(int64_t)c.y+c.height) {
   *index=c.item_index;return NUSANTARA_ARM64_FM_GRID_OK;
  }
 }
 return NUSANTARA_ARM64_FM_GRID_OUT_OF_RANGE;
}
