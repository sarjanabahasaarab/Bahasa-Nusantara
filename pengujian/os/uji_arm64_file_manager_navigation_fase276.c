/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/arm64/file-manager-navigation-v1.h"
#include <assert.h>
#include <string.h>
int main(void) {
 static const nusantara_arm64_vfs_entry_t fs[]={
  {"/",NUSANTARA_ARM64_VFS_DIRECTORY,0u},
  {"/DOKUMEN",NUSANTARA_ARM64_VFS_DIRECTORY,0u},
  {"/GAMBAR",NUSANTARA_ARM64_VFS_DIRECTORY,0u},
  {"/CATATAN.TXT",NUSANTARA_ARM64_VFS_FILE,123u},
  {"/DOKUMEN/ARSIP",NUSANTARA_ARM64_VFS_DIRECTORY,0u},
  {"/DOKUMEN/RAPAT.TXT",NUSANTARA_ARM64_VFS_FILE,456u}
 };
 nusantara_arm64_file_manager_navigation_t nav;
 assert(nusantara_arm64_file_manager_navigation_init_v1(&nav,fs,6u,"/")==NUSANTARA_ARM64_FILE_MANAGER_NAV_OK);
 assert(strcmp(nusantara_arm64_file_manager_navigation_path_v1(&nav),"/")==0);
 assert(!nusantara_arm64_file_manager_navigation_can_back_v1(&nav));
 assert(nusantara_arm64_file_manager_navigation_open_v1(&nav,fs,6u,"DOKUMEN")==NUSANTARA_ARM64_FILE_MANAGER_NAV_OK);
 assert(strcmp(nusantara_arm64_file_manager_navigation_path_v1(&nav),"/DOKUMEN")==0);
 assert(nusantara_arm64_file_manager_navigation_can_back_v1(&nav));
 assert(nusantara_arm64_file_manager_navigation_open_v1(&nav,fs,6u,"ARSIP")==NUSANTARA_ARM64_FILE_MANAGER_NAV_OK);
 assert(strcmp(nusantara_arm64_file_manager_navigation_path_v1(&nav),"/DOKUMEN/ARSIP")==0);
 assert(nusantara_arm64_file_manager_navigation_back_v1(&nav,fs,6u)==NUSANTARA_ARM64_FILE_MANAGER_NAV_OK);
 assert(strcmp(nusantara_arm64_file_manager_navigation_path_v1(&nav),"/DOKUMEN")==0);
 assert(nusantara_arm64_file_manager_navigation_forward_v1(&nav,fs,6u)==NUSANTARA_ARM64_FILE_MANAGER_NAV_OK);
 assert(strcmp(nusantara_arm64_file_manager_navigation_path_v1(&nav),"/DOKUMEN/ARSIP")==0);
 assert(nusantara_arm64_file_manager_navigation_back_v1(&nav,fs,6u)==NUSANTARA_ARM64_FILE_MANAGER_NAV_OK);
 assert(nusantara_arm64_file_manager_navigation_open_v1(&nav,fs,6u,"GAMBAR")==NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_FOUND);
 assert(strcmp(nusantara_arm64_file_manager_navigation_path_v1(&nav),"/DOKUMEN")==0);
 assert(nusantara_arm64_file_manager_navigation_open_v1(&nav,fs,6u,"RAPAT.TXT")==NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_DIRECTORY);
 assert(nusantara_arm64_file_manager_navigation_open_v1(&nav,fs,6u,"..")==NUSANTARA_ARM64_FILE_MANAGER_NAV_INVALID_ARGUMENT);
 assert(nusantara_arm64_file_manager_navigation_forward_v1(&nav,fs,6u)==NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_FOUND);
 assert(nusantara_arm64_file_manager_navigation_init_v1(&nav,fs,6u,"/CATATAN.TXT")==NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_DIRECTORY);
 return 0;
}
