/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-navigation-v1.h"
#include <string.h>
static nusantara_arm64_file_manager_nav_status_t directory_exists(
 const nusantara_arm64_vfs_entry_t *entries,size_t count,const char *path) {
 size_t i;
 if(!entries||count==0u||count>NUSANTARA_ARM64_FILE_MANAGER_ENTRY_MAX)
  return NUSANTARA_ARM64_FILE_MANAGER_NAV_INVALID_ARGUMENT;
 for(i=0u;i<count;i++) {
  if(!entries[i].path)return NUSANTARA_ARM64_FILE_MANAGER_NAV_VFS_ERROR;
  if(strcmp(entries[i].path,path)==0) {
   return entries[i].kind==NUSANTARA_ARM64_VFS_DIRECTORY?
    NUSANTARA_ARM64_FILE_MANAGER_NAV_OK:
    NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_DIRECTORY;
  }
 }
 return NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_FOUND;
}
static int valid_child_name(const char *name) {
 size_t i,n;
 if(!name)return 0;
 n=strlen(name);
 if(n==0u||n>=NUSANTARA_ARM64_VFS_MAX_PATH||
    (n==1u&&name[0]=='.')||(n==2u&&name[0]=='.'&&name[1]=='.'))return 0;
 for(i=0u;i<n;i++)if(name[i]=='/'||name[i]=='\\'||name[i]==':'||name[i]<32)return 0;
 return 1;
}
static nusantara_arm64_file_manager_nav_status_t move_to(
 nusantara_arm64_file_manager_navigation_t *nav,
 const nusantara_arm64_vfs_entry_t *entries,size_t count,size_t target) {
 nusantara_arm64_file_manager_nav_status_t s;
 if(!nav||nav->history_count==0u||nav->history_count>NUSANTARA_ARM64_FILE_MANAGER_HISTORY_MAX||
    target>=nav->history_count)return NUSANTARA_ARM64_FILE_MANAGER_NAV_INVALID_ARGUMENT;
 s=directory_exists(entries,count,nav->history[target]);
 if(s!=NUSANTARA_ARM64_FILE_MANAGER_NAV_OK)return s;
 nav->history_index=target;return NUSANTARA_ARM64_FILE_MANAGER_NAV_OK;
}
nusantara_arm64_file_manager_nav_status_t
nusantara_arm64_file_manager_navigation_init_v1(
 nusantara_arm64_file_manager_navigation_t *nav,
 const nusantara_arm64_vfs_entry_t *entries,size_t count,const char *initial_path) {
 nusantara_arm64_file_manager_nav_status_t s;
 size_t n;
 if(!nav||!initial_path)return NUSANTARA_ARM64_FILE_MANAGER_NAV_INVALID_ARGUMENT;
 s=directory_exists(entries,count,initial_path);
 if(s!=NUSANTARA_ARM64_FILE_MANAGER_NAV_OK)return s;
 n=strlen(initial_path);
 if(n>=NUSANTARA_ARM64_VFS_MAX_PATH)return NUSANTARA_ARM64_FILE_MANAGER_NAV_INVALID_ARGUMENT;
 memset(nav,0,sizeof(*nav));memcpy(nav->history[0],initial_path,n+1u);
 nav->history_count=1u;nav->history_index=0u;
 return NUSANTARA_ARM64_FILE_MANAGER_NAV_OK;
}
nusantara_arm64_file_manager_nav_status_t
nusantara_arm64_file_manager_navigation_open_v1(
 nusantara_arm64_file_manager_navigation_t *nav,
 const nusantara_arm64_vfs_entry_t *entries,size_t count,const char *child) {
 nusantara_arm64_vfs_item_t items[NUSANTARA_ARM64_FILE_MANAGER_ENTRY_MAX];
 size_t n=0u,i,path_len,child_len;
 const char *current;char next[NUSANTARA_ARM64_VFS_MAX_PATH];
 nusantara_arm64_vfs_status_t vs;
 nusantara_arm64_file_manager_nav_status_t s;
 if(!nav||nav->history_count==0u||nav->history_count>NUSANTARA_ARM64_FILE_MANAGER_HISTORY_MAX||
    nav->history_index>=nav->history_count||!valid_child_name(child))
  return NUSANTARA_ARM64_FILE_MANAGER_NAV_INVALID_ARGUMENT;
 current=nav->history[nav->history_index];
 vs=nusantara_arm64_vfs_list_directory_v1(entries,count,current,items,
   NUSANTARA_ARM64_FILE_MANAGER_ENTRY_MAX,&n);
 if(vs!=NUSANTARA_ARM64_VFS_OK)return NUSANTARA_ARM64_FILE_MANAGER_NAV_VFS_ERROR;
 child_len=strlen(child);
 for(i=0u;i<n;i++)if(strcmp(items[i].name,child)==0) {
  if(items[i].kind!=NUSANTARA_ARM64_VFS_DIRECTORY)
   return NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_DIRECTORY;
  break;
 }
 if(i==n)return NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_FOUND;
 path_len=strlen(current);
 if(path_len+child_len+(path_len==1u?0u:1u)>=sizeof(next))
  return NUSANTARA_ARM64_FILE_MANAGER_NAV_INVALID_ARGUMENT;
 memcpy(next,current,path_len);
 if(path_len!=1u)next[path_len++]='/';
 memcpy(next+path_len,child,child_len+1u);
 s=directory_exists(entries,count,next);
 if(s!=NUSANTARA_ARM64_FILE_MANAGER_NAV_OK)return s;
 if(strcmp(next,current)==0)return NUSANTARA_ARM64_FILE_MANAGER_NAV_OK;
 if(nav->history_index+1u<NUSANTARA_ARM64_FILE_MANAGER_HISTORY_MAX) {
  ++nav->history_index;
 } else {
  memmove(nav->history,nav->history+1u,
   (NUSANTARA_ARM64_FILE_MANAGER_HISTORY_MAX-1u)*sizeof(nav->history[0]));
  nav->history_index=NUSANTARA_ARM64_FILE_MANAGER_HISTORY_MAX-1u;
 }
 memcpy(nav->history[nav->history_index],next,strlen(next)+1u);
 nav->history_count=nav->history_index+1u;
 return NUSANTARA_ARM64_FILE_MANAGER_NAV_OK;
}
nusantara_arm64_file_manager_nav_status_t
nusantara_arm64_file_manager_navigation_back_v1(
 nusantara_arm64_file_manager_navigation_t *nav,
 const nusantara_arm64_vfs_entry_t *entries,size_t count) {
 if(!nav||nav->history_count==0u||nav->history_index==0u)
  return NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_FOUND;
 return move_to(nav,entries,count,nav->history_index-1u);
}
nusantara_arm64_file_manager_nav_status_t
nusantara_arm64_file_manager_navigation_forward_v1(
 nusantara_arm64_file_manager_navigation_t *nav,
 const nusantara_arm64_vfs_entry_t *entries,size_t count) {
 if(!nav||nav->history_count==0u||nav->history_index+1u>=nav->history_count)
  return NUSANTARA_ARM64_FILE_MANAGER_NAV_NOT_FOUND;
 return move_to(nav,entries,count,nav->history_index+1u);
}
const char *nusantara_arm64_file_manager_navigation_path_v1(
 const nusantara_arm64_file_manager_navigation_t *nav) {
 if(!nav||nav->history_count==0u||nav->history_index>=nav->history_count)return (const char *)0;
 return nav->history[nav->history_index];
}
int nusantara_arm64_file_manager_navigation_can_back_v1(
 const nusantara_arm64_file_manager_navigation_t *nav) {
 return nav&&nav->history_count>0u&&nav->history_index>0u;
}
int nusantara_arm64_file_manager_navigation_can_forward_v1(
 const nusantara_arm64_file_manager_navigation_t *nav) {
 return nav&&nav->history_count>0u&&nav->history_index+1u<nav->history_count;
}
