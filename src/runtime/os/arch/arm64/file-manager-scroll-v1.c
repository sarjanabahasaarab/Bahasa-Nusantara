/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-scroll-v1.h"
#define FM_SCROLLBAR_MIN_THUMB 24u
static size_t clamp_first(size_t row,size_t total_rows,size_t visible_rows,uint32_t cols) {
 size_t max_row=total_rows>visible_rows?total_rows-visible_rows:0u;
 if(row>max_row)row=max_row;
 return row*(size_t)cols;
}
nusantara_arm64_fm_scroll_status_t nusantara_arm64_fm_scroll_sync_v1(
 nusantara_arm64_fm_scroll_state_t *s,uint32_t w,uint32_t h,size_t total) {
 nusantara_arm64_fm_grid_layout_t l;size_t row;
 if(!s)return NUSANTARA_ARM64_FM_SCROLL_INVALID_ARGUMENT;
 if(nusantara_arm64_fm_grid_layout_build_v1(w,h,total,0u,&l)!=NUSANTARA_ARM64_FM_GRID_OK)
  return NUSANTARA_ARM64_FM_SCROLL_LAYOUT_ERROR;
 row=s->columns?s->first_item/(size_t)s->columns:0u;
 s->total_items=total;s->columns=l.columns;s->visible_rows=l.visible_rows;
 s->total_rows=l.total_rows;s->viewport_width=w;s->viewport_height=h;
 s->first_item=clamp_first(row,l.total_rows,l.visible_rows,l.columns);
 return NUSANTARA_ARM64_FM_SCROLL_OK;
}
nusantara_arm64_fm_scroll_status_t nusantara_arm64_fm_scroll_apply_v1(
 nusantara_arm64_fm_scroll_state_t *s,nusantara_arm64_fm_scroll_action_t a) {
 size_t row,step;
 if(!s||s->columns==0u)return NUSANTARA_ARM64_FM_SCROLL_INVALID_ARGUMENT;
 row=s->first_item/(size_t)s->columns;
 step=(a==NUSANTARA_ARM64_FM_SCROLL_PAGE_UP||a==NUSANTARA_ARM64_FM_SCROLL_PAGE_DOWN)?
      (size_t)s->visible_rows:1u;
 switch(a) {
 case NUSANTARA_ARM64_FM_SCROLL_LINE_UP: case NUSANTARA_ARM64_FM_SCROLL_PAGE_UP:
  row=row>step?row-step:0u;break;
 case NUSANTARA_ARM64_FM_SCROLL_LINE_DOWN: case NUSANTARA_ARM64_FM_SCROLL_PAGE_DOWN:
  if(row<=SIZE_MAX-step)row+=step;else row=SIZE_MAX;break;
 case NUSANTARA_ARM64_FM_SCROLL_HOME:row=0u;break;
 case NUSANTARA_ARM64_FM_SCROLL_END:row=s->total_rows;break;
 default:return NUSANTARA_ARM64_FM_SCROLL_INVALID_ARGUMENT;
 }
 s->first_item=clamp_first(row,s->total_rows,s->visible_rows,s->columns);
 return NUSANTARA_ARM64_FM_SCROLL_OK;
}
nusantara_arm64_fm_scroll_status_t nusantara_arm64_fm_scrollbar_build_v1(
 const nusantara_arm64_fm_scroll_state_t *s,int32_t x,int32_t y,uint32_t h,
 nusantara_arm64_fm_scrollbar_t *o) {
 uint64_t thumb,travel,pos;
 if(!s||!o||h==0u||s->columns==0u)return NUSANTARA_ARM64_FM_SCROLL_INVALID_ARGUMENT;
 o->track_x=x;o->track_y=y;o->track_height=h;
 o->visible=s->total_rows>s->visible_rows;
 if(!o->visible){o->thumb_height=h;o->thumb_y=0u;return NUSANTARA_ARM64_FM_SCROLL_OK;}
 thumb=((uint64_t)h*s->visible_rows)/(s->total_rows?s->total_rows:1u);
 if(thumb<FM_SCROLLBAR_MIN_THUMB)thumb=FM_SCROLLBAR_MIN_THUMB;
 if(thumb>h)thumb=h;
 travel=(uint64_t)h-thumb;
 pos=(uint64_t)(s->first_item/(size_t)s->columns)*travel/
     (s->total_rows-s->visible_rows);
 o->thumb_height=(uint32_t)thumb;o->thumb_y=(uint32_t)pos;
 return NUSANTARA_ARM64_FM_SCROLL_OK;
}
nusantara_arm64_fm_scroll_status_t nusantara_arm64_fm_scrollbar_drag_v1(
 nusantara_arm64_fm_scroll_state_t *s,uint32_t offset,int32_t py,int32_t ty,uint32_t h) {
 uint64_t thumb,travel,relative,row,max_row;
 if(!s||s->columns==0u||h==0u)return NUSANTARA_ARM64_FM_SCROLL_INVALID_ARGUMENT;
 if(s->total_rows<=s->visible_rows){s->first_item=0u;return NUSANTARA_ARM64_FM_SCROLL_OK;}
 thumb=((uint64_t)h*s->visible_rows)/s->total_rows;
 if(thumb<FM_SCROLLBAR_MIN_THUMB)thumb=FM_SCROLLBAR_MIN_THUMB;
 if(thumb>h)thumb=h;
 travel=(uint64_t)h-thumb;
 if(travel==0u){s->first_item=0u;return NUSANTARA_ARM64_FM_SCROLL_OK;}
 relative=py<ty?0u:(uint64_t)(py-ty);
 if(relative>offset)relative-=offset;else relative=0u;
 if(relative>travel)relative=travel;
 max_row=s->total_rows-s->visible_rows;
 row=relative*max_row/travel;
 s->first_item=(size_t)row*(size_t)s->columns;
 return NUSANTARA_ARM64_FM_SCROLL_OK;
}
