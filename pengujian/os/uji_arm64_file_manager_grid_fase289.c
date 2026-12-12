/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-grid-v1.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
 nusantara_arm64_fm_grid_layout_t l;
 nusantara_arm64_fm_grid_cell_t c;
 size_t hit,i;
 assert(nusantara_arm64_fm_grid_layout_build_v1(640u,480u,128u,0u,&l)==NUSANTARA_ARM64_FM_GRID_OK);
 assert(l.columns==3u&&l.visible_rows==3u&&l.visible_count==9u);
 assert(nusantara_arm64_fm_grid_cell_at_v1(&l,0u,&c)==NUSANTARA_ARM64_FM_GRID_OK&&c.item_index==0u&&c.x==16&&c.y==16);
 assert(nusantara_arm64_fm_grid_cell_at_v1(&l,8u,&c)==NUSANTARA_ARM64_FM_GRID_OK&&c.item_index==8u&&c.x==336&&c.y==256);
 assert(nusantara_arm64_fm_grid_hit_test_v1(&l,20,20,&hit)==NUSANTARA_ARM64_FM_GRID_OK&&hit==0u);
 assert(nusantara_arm64_fm_grid_hit_test_v1(&l,160,20,&hit)==NUSANTARA_ARM64_FM_GRID_OUT_OF_RANGE);
 assert(nusantara_arm64_fm_grid_layout_build_v1(1000u,700u,128u,0u,&l)==NUSANTARA_ARM64_FM_GRID_OK);
 assert(l.columns==6u&&l.visible_rows==5u&&l.visible_count==30u);
 assert(nusantara_arm64_fm_grid_layout_build_v1(1000u,700u,128u,30u,&l)==NUSANTARA_ARM64_FM_GRID_OK);
 assert(l.visible_count==30u);
 assert(nusantara_arm64_fm_grid_cell_at_v1(&l,0u,&c)==NUSANTARA_ARM64_FM_GRID_OK&&c.item_index==30u&&c.y==16);
 assert(nusantara_arm64_fm_grid_layout_build_v1(640u,480u,128u,2u,&l)==NUSANTARA_ARM64_FM_GRID_OUT_OF_RANGE);
 assert(nusantara_arm64_fm_grid_layout_build_v1(640u,480u,128u,128u,&l)==NUSANTARA_ARM64_FM_GRID_OK&&l.visible_count==0u);
 assert(nusantara_arm64_fm_grid_layout_build_v1(200u,100u,2u,0u,&l)==NUSANTARA_ARM64_FM_GRID_INVALID_ARGUMENT);
 assert(nusantara_arm64_fm_grid_layout_build_v1(640u,480u,0u,0u,&l)==NUSANTARA_ARM64_FM_GRID_OK&&l.visible_count==0u);
 for(i=0u;i<l.visible_count;i++)assert(nusantara_arm64_fm_grid_cell_at_v1(&l,i,&c)==NUSANTARA_ARM64_FM_GRID_OK);
 puts("Fase 289: layout grid dinamis lulus.");return 0;
}
