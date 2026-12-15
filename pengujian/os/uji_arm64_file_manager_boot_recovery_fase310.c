/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-boot-recovery-v1.h"
#include <assert.h>
#include <string.h>
static void setbit(uint8_t *b,unsigned n){b[n/8u]|=(uint8_t)(1u<<(n%8u));}
int main(void){
 nusantara_arm64_fm_superblock_t sb={512u,128u,2u,2u,1u,1u};
 nusantara_arm64_fm_store_t m; nusantara_arm64_fm_file_extent_map_t x;
 uint8_t bitmap[16];memset(&m,0,sizeof(m));memset(&x,0,sizeof(x));memset(bitmap,0,sizeof(bitmap));
 m.count=2u;strcpy(m.entries[0].path,"/");m.entries[0].kind=NUSANTARA_ARM64_FM_DIRECTORY;
 strcpy(m.entries[1].path,"/dokumen.txt");m.entries[1].kind=NUSANTARA_ARM64_FM_FILE;m.entries[1].size_bytes=512u;
 x.count=1u;strcpy(x.entries[0].path,"/dokumen.txt");x.entries[0].extent_count=1u;
 x.entries[0].extents[0].first_block=4u;x.entries[0].extents[0].block_count=1u;
 setbit(bitmap,0u);setbit(bitmap,1u);setbit(bitmap,2u);setbit(bitmap,3u);setbit(bitmap,4u);
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_OK);
 /* Bit teralokasi di area data tanpa extent pemilik adalah orphan allocation. */
 setbit(bitmap,5u);
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR);
 bitmap[0]&=(uint8_t)~(1u<<5u);
 bitmap[0]&=(uint8_t)~(1u<<1u);
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR);
 setbit(bitmap,1u);bitmap[0]&=(uint8_t)~(1u<<4u);
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR);
 setbit(bitmap,4u);strcpy(m.entries[1].path,"/hilang/dokumen.txt");
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR);
 strcpy(m.entries[1].path,"/../dokumen.txt");
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR);
 strcpy(m.entries[1].path,"/dir/./dokumen.txt");
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR);
 strcpy(m.entries[1].path,"/dokumen\x01.txt");
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_METADATA_ERROR);
 strcpy(m.entries[1].path,"/dokumen.txt");
 strcpy(x.entries[0].path,"/dir/../dokumen.txt");
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR);
 strcpy(x.entries[0].path,"/dokumen.txt");
 strcpy(m.entries[1].path,"/dokumen.txt");x.entries[0].extents[0].first_block=2u;
 assert(nusantara_arm64_fm_boot_validate_v1(&sb,&m,&x,bitmap,sizeof(bitmap))==NUSANTARA_ARM64_FM_BOOT_EXTENT_ERROR);

 /* Volume dengan jumlah blok bukan kelipatan delapan: bit padding wajib nol. */
 {
  nusantara_arm64_fm_superblock_t odd=sb;
  uint8_t odd_bitmap[17];memset(odd_bitmap,0,sizeof(odd_bitmap));
  odd.total_blocks=130u;
  setbit(odd_bitmap,0u);setbit(odd_bitmap,1u);setbit(odd_bitmap,2u);
  setbit(odd_bitmap,3u);setbit(odd_bitmap,4u);
  assert(nusantara_arm64_fm_boot_validate_v1(&odd,&m,&x,odd_bitmap,sizeof(odd_bitmap))==NUSANTARA_ARM64_FM_BOOT_OK);
  setbit(odd_bitmap,130u); /* di luar blok 0..129 */
  assert(nusantara_arm64_fm_boot_validate_v1(&odd,&m,&x,odd_bitmap,sizeof(odd_bitmap))==NUSANTARA_ARM64_FM_BOOT_BITMAP_ERROR);
 }
 return 0;
}
