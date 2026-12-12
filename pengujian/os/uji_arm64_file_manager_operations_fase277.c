/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/arm64/file-manager-operations-v1.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
 nusantara_arm64_fm_store_t s;
 size_t before;
 assert(nusantara_arm64_fm_store_init_v1(&s)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/DOKUMEN",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/GAMBAR",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/DOKUMEN/NOTA.TXT",NUSANTARA_ARM64_FM_FILE,4096u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/DOKUMEN/ARSIP",NUSANTARA_ARM64_FM_DIRECTORY,0u)==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_copy_file_v1(&s,"/DOKUMEN/NOTA.TXT","/GAMBAR/SALINAN.TXT")==NUSANTARA_ARM64_FM_OK);
 assert(s.count==6u&&s.entries[5].size_bytes==4096u);
 assert(nusantara_arm64_fm_copy_file_v1(&s,"/DOKUMEN/NOTA.TXT","/GAMBAR/SALINAN.TXT")==NUSANTARA_ARM64_FM_ALREADY_EXISTS);
 assert(nusantara_arm64_fm_move_file_v1(&s,"/GAMBAR/SALINAN.TXT","/GAMBAR/ PINDAH.TXT")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_rename_file_v1(&s,"/GAMBAR/ PINDAH.TXT","PINDAH.TXT")==NUSANTARA_ARM64_FM_OK);
 assert(strcmp(s.entries[5].path,"/GAMBAR/PINDAH.TXT")==0);
 assert(nusantara_arm64_fm_move_file_v1(&s,"/GAMBAR/PINDAH.TXT","/DOKUMEN/PINDAH.TXT")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_delete_file_v1(&s,"/DOKUMEN/PINDAH.TXT")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_delete_file_v1(&s,"/DOKUMEN/PINDAH.TXT")==NUSANTARA_ARM64_FM_NOT_FOUND);
 assert(nusantara_arm64_fm_delete_file_v1(&s,"/DOKUMEN")==NUSANTARA_ARM64_FM_NOT_FILE);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/DOKUMEN/../EVIL",NUSANTARA_ARM64_FM_FILE,1u)==NUSANTARA_ARM64_FM_INVALID_PATH);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/MISSING/FILE.TXT",NUSANTARA_ARM64_FM_FILE,1u)==NUSANTARA_ARM64_FM_NOT_FOUND);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/DOKUMEN/NOTA.TXT",NUSANTARA_ARM64_FM_FILE,1u)==NUSANTARA_ARM64_FM_ALREADY_EXISTS);
 assert(nusantara_arm64_fm_rename_file_v1(&s,"/DOKUMEN/NOTA.TXT","../BURUK.TXT")==NUSANTARA_ARM64_FM_INVALID_PATH);
 assert(nusantara_arm64_fm_move_file_v1(&s,"/DOKUMEN/NOTA.TXT","/DOKUMEN/ARSIP/NOTA.TXT")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_delete_file_v1(&s,"/DOKUMEN/ARSIP/NOTA.TXT")==NUSANTARA_ARM64_FM_OK);
 assert(nusantara_arm64_fm_move_file_v1(&s,"/DOKUMEN/NOTA.TXT","/GAMBAR/NOTA.TXT")==NUSANTARA_ARM64_FM_NOT_FOUND);
 assert(nusantara_arm64_fm_store_init_v1(&s)==NUSANTARA_ARM64_FM_OK);
 for(before=0u;before<NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX-1u;before++) {
  char path[64];(void)snprintf(path,sizeof(path),"/F%03u.TXT",(unsigned)before);
  assert(nusantara_arm64_fm_add_entry_v1(&s,path,NUSANTARA_ARM64_FM_FILE,before)==NUSANTARA_ARM64_FM_OK);
 }
 assert(s.count==NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX);
 assert(nusantara_arm64_fm_add_entry_v1(&s,"/PENUH.TXT",NUSANTARA_ARM64_FM_FILE,0u)==NUSANTARA_ARM64_FM_NO_SPACE);
 return 0;
}
