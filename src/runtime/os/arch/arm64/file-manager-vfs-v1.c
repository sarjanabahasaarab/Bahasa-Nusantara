/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-vfs-v1.h"
#include <string.h>
static int canonical_path(const char *p) {
 size_t i,segment_start=1u,segment_len=0u;
 if(!p||p[0]!='/')return 0;
 if(p[1]=='\0')return 1;
 for(i=1u;;i++) {
  char ch=p[i];
  if(ch=='/'||ch=='\0') {
   if(segment_len==0u||(segment_len==1u&&p[segment_start]=='.')||
      (segment_len==2u&&p[segment_start]=='.'&&p[segment_start+1u]=='.'))
    return 0;
   if(ch=='\0')return 1;
   segment_start=i+1u;segment_len=0u;
  } else {
   if(ch=='\\'||ch==':'||ch<32)return 0;
   ++segment_len;
   if(segment_len>=NUSANTARA_ARM64_VFS_MAX_PATH)return 0;
  }
 }
}
static int direct_child(const char *dir,const char *path,const char **name,size_t *len) {
 size_t d=strlen(dir),p=strlen(path),start;
 if(d==1u) {
  if(path[0]!='/'||p<2u)return 0;
  start=1u;
 } else {
  if(p<=d||memcmp(dir,path,d)!=0||path[d]!='/')return 0;
  start=d+1u;
 }
 if(start>=p)return 0;
 {
  size_t i;
  for(i=start;i<p;i++)if(path[i]=='/')return 0;
  *name=path+start;*len=p-start;
 }
 return 1;
}
nusantara_arm64_vfs_status_t nusantara_arm64_vfs_list_directory_v1(
 const nusantara_arm64_vfs_entry_t *entries,size_t entry_count,
 const char *directory,nusantara_arm64_vfs_item_t *items,
 size_t item_capacity,size_t *out_count) {
 size_t i,n=0u;
 if(!out_count||(entry_count&&!entries)||(item_capacity&&!items))
  return NUSANTARA_ARM64_VFS_INVALID_ARGUMENT;
 *out_count=0u;
 if(!canonical_path(directory))return NUSANTARA_ARM64_VFS_INVALID_PATH;
 if(item_capacity<entry_count)return NUSANTARA_ARM64_VFS_BUFFER_TOO_SMALL;
 for(i=0u;i<entry_count;i++) {
  const char *name;size_t len,j;
  if(!entries[i].path||!canonical_path(entries[i].path)||
     (entries[i].kind!=NUSANTARA_ARM64_VFS_DIRECTORY&&
      entries[i].kind!=NUSANTARA_ARM64_VFS_FILE)||
     (entries[i].kind==NUSANTARA_ARM64_VFS_DIRECTORY&&entries[i].size_bytes!=0u))
   return NUSANTARA_ARM64_VFS_INVALID_ARGUMENT;
  if(!direct_child(directory,entries[i].path,&name,&len))continue;
  if(len>=NUSANTARA_ARM64_VFS_MAX_PATH)return NUSANTARA_ARM64_VFS_INVALID_PATH;
  for(j=0u;j<n;j++) {
   if(strlen(items[j].name)==len&&memcmp(items[j].name,name,len)==0)
    return NUSANTARA_ARM64_VFS_INVALID_ARGUMENT;
  }
  memcpy(items[n].name,name,len);items[n].name[len]='\0';
  items[n].kind=entries[i].kind;
  items[n].size_bytes=entries[i].size_bytes;
  ++n;
 }
 *out_count=n;return NUSANTARA_ARM64_VFS_OK;
}
