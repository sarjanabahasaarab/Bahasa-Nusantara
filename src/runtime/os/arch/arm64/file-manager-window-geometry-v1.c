/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-window-geometry-v1.h"
#include <limits.h>
#include <stdint.h>
static int bounds(const nusantara_arm64_fm_window_viewport_v1_t *v,int64_t *l,int64_t *t,int64_t *r,int64_t *b) {
 int64_t wr,wb;
 if(!v||!v->window.width||!v->window.height||v->window.width>(uint32_t)INT32_MAX||v->window.height>(uint32_t)INT32_MAX)return 0;
 wr=(int64_t)v->window.x+v->window.width; wb=(int64_t)v->window.y+v->window.height;
 *l=(int64_t)v->window.x+v->inset_left; *t=(int64_t)v->window.y+v->inset_top;
 *r=wr-v->inset_right; *b=wb-v->inset_bottom;
 return *l<*r&&*t<*b&&*l>=INT32_MIN&&*t>=INT32_MIN&&*r<=(int64_t)INT32_MAX+1&&*b<=(int64_t)INT32_MAX+1;
}
nusantara_arm64_fm_geometry_status_t nusantara_arm64_fm_window_map_pointer_v1(
 const nusantara_arm64_fm_window_viewport_v1_t *v,int32_t sx,int32_t sy,int32_t *cx,int32_t *cy) {
 int64_t l,t,r,b,x,y;
 if(!cx||!cy||!bounds(v,&l,&t,&r,&b))return NUSANTARA_ARM64_FM_GEOMETRY_INVALID_ARGUMENT;
 if((int64_t)sx<l||(int64_t)sx>=r||(int64_t)sy<t||(int64_t)sy>=b)return NUSANTARA_ARM64_FM_GEOMETRY_OUTSIDE_CONTENT;
 x=(int64_t)sx-l;y=(int64_t)sy-t;
 if(x>INT32_MAX||y>INT32_MAX)return NUSANTARA_ARM64_FM_GEOMETRY_INVALID_ARGUMENT;
 *cx=(int32_t)x;*cy=(int32_t)y;return NUSANTARA_ARM64_FM_GEOMETRY_OK;
}
nusantara_arm64_fm_geometry_status_t nusantara_arm64_fm_window_clip_rect_v1(
 const nusantara_arm64_fm_window_viewport_v1_t *v,const nusantara_arm64_fm_rect_v1_t *s,nusantara_arm64_fm_rect_v1_t *d) {
 int64_t l,t,r,b,sr,sb,il,it,ir,ib;
 if(!s||!d||!s->width||!s->height||s->width>(uint32_t)INT32_MAX||s->height>(uint32_t)INT32_MAX||!bounds(v,&l,&t,&r,&b))return NUSANTARA_ARM64_FM_GEOMETRY_INVALID_ARGUMENT;
 sr=(int64_t)s->x+s->width;sb=(int64_t)s->y+s->height;
 il=(int64_t)s->x>l?s->x:l;it=(int64_t)s->y>t?s->y:t;ir=sr<r?sr:r;ib=sb<b?sb:b;
 if(il>=ir||it>=ib)return NUSANTARA_ARM64_FM_GEOMETRY_EMPTY_INTERSECTION;
 if(il-l>INT32_MAX||it-t>INT32_MAX||ir-il>UINT32_MAX||ib-it>UINT32_MAX)return NUSANTARA_ARM64_FM_GEOMETRY_INVALID_ARGUMENT;
 d->x=(int32_t)(il-l);d->y=(int32_t)(it-t);d->width=(uint32_t)(ir-il);d->height=(uint32_t)(ib-it);
 return NUSANTARA_ARM64_FM_GEOMETRY_OK;
}
