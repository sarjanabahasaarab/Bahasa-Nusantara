/* SPDX-License-Identifier: Apache-2.0 */
#include "../../src/runtime/os/arch/arm64/file-manager-vfs-v1.h"
#include <assert.h>
#include <string.h>
int main(void) {
 static const nusantara_arm64_vfs_entry_t fs[]={
  {"/",NUSANTARA_ARM64_VFS_DIRECTORY,0u},
  {"/DOKUMEN",NUSANTARA_ARM64_VFS_DIRECTORY,0u},
  {"/GAMBAR",NUSANTARA_ARM64_VFS_DIRECTORY,0u},
  {"/CATATAN.TXT",NUSANTARA_ARM64_VFS_FILE,125u},
  {"/DOKUMEN/RAPAT.TXT",NUSANTARA_ARM64_VFS_FILE,4096u},
  {"/DOKUMEN/ARSIP",NUSANTARA_ARM64_VFS_DIRECTORY,0u}
 };
 nusantara_arm64_vfs_item_t items[8];size_t n=99u;
 assert(nusantara_arm64_vfs_list_directory_v1(fs,6u,"/",items,8u,&n)==NUSANTARA_ARM64_VFS_OK);
 assert(n==3u);
 assert(strcmp(items[0].name,"DOKUMEN")==0);
 assert(strcmp(items[1].name,"GAMBAR")==0);
 assert(strcmp(items[2].name,"CATATAN.TXT")==0);
 assert(items[2].kind==NUSANTARA_ARM64_VFS_FILE&&items[2].size_bytes==125u);
 assert(nusantara_arm64_vfs_list_directory_v1(fs,6u,"/DOKUMEN",items,8u,&n)==NUSANTARA_ARM64_VFS_OK);
 assert(n==2u&&strcmp(items[0].name,"RAPAT.TXT")==0);
 assert(nusantara_arm64_vfs_list_directory_v1(fs,6u,"/DOKUMEN/",items,8u,&n)==NUSANTARA_ARM64_VFS_INVALID_PATH);
 assert(nusantara_arm64_vfs_list_directory_v1(fs,6u,"/../",items,8u,&n)==NUSANTARA_ARM64_VFS_INVALID_PATH);
 assert(nusantara_arm64_vfs_list_directory_v1(fs,6u,"/..",items,8u,&n)==NUSANTARA_ARM64_VFS_INVALID_PATH);
 assert(nusantara_arm64_vfs_list_directory_v1(fs,6u,"/DOKUMEN/../GAMBAR",items,8u,&n)==NUSANTARA_ARM64_VFS_INVALID_PATH);
 assert(nusantara_arm64_vfs_list_directory_v1(fs,6u,"/DOKUMEN",items,1u,&n)==NUSANTARA_ARM64_VFS_BUFFER_TOO_SMALL);
 assert(n==0u);
 {
  static const nusantara_arm64_vfs_entry_t bad[]={
   {"/A",NUSANTARA_ARM64_VFS_FILE,1u},{"/A",NUSANTARA_ARM64_VFS_FILE,2u}
  };
  assert(nusantara_arm64_vfs_list_directory_v1(bad,2u,"/",items,2u,&n)==NUSANTARA_ARM64_VFS_INVALID_ARGUMENT);
 }
 return 0;
}
