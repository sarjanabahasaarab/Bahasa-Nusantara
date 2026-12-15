/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-actions-v1.h"
#include <string.h>
static int valid_directory(const nusantara_arm64_fm_store_t *s,const char *p) {
 size_t i;
 for(i=0u;i<s->count;i++)if(strcmp(s->entries[i].path,p)==0)
  return s->entries[i].kind==NUSANTARA_ARM64_FM_DIRECTORY;
 return 0;
}
static int direct_child(const char *dir,const char *path,const char **name,size_t *len) {
 size_t d=strlen(dir),p=strlen(path),start,i;
 if(d==1u) {if(path[0]!='/'||p<2u)return 0;start=1u;}
 else {if(p<=d||memcmp(dir,path,d)!=0||path[d]!='/')return 0;start=d+1u;}
 if(start>=p)return 0;
 for(i=start;i<p;i++)if(path[i]=='/')return 0;
 *name=path+start;*len=p-start;return 1;
}
static nusantara_arm64_fm_status_t make_destination(
 const char *directory,const char *name,char *out,size_t capacity) {
 size_t d,n;
 if(!directory||!name||!out)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 d=strlen(directory);n=strlen(name);
 if(n==0u||d+n+(d==1u?0u:1u)>=capacity)return NUSANTARA_ARM64_FM_INVALID_PATH;
 memcpy(out,directory,d);
 if(d!=1u)out[d++]='/';
 memcpy(out+d,name,n+1u);return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_controller_refresh_v1(
 nusantara_arm64_fm_controller_t *c) {
 size_t i,n=0u;
 if(!c||!c->store)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 if(!valid_directory(c->store,c->current_directory))return NUSANTARA_ARM64_FM_NOT_FOUND;
 for(i=0u;i<c->store->count;i++) {
  const char *name;size_t len;
  if(!direct_child(c->current_directory,c->store->entries[i].path,&name,&len))continue;
  if(n>=NUSANTARA_ARM64_FM_VIEW_MAX||len>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX)
   return NUSANTARA_ARM64_FM_NO_SPACE;
  memcpy(c->items[n].name,name,len);c->items[n].name[len]='\0';
  strcpy(c->items[n].path,c->store->entries[i].path);
  c->items[n].kind=c->store->entries[i].kind;
  c->items[n].size_bytes=c->store->entries[i].size_bytes;++n;
 }
 c->item_count=n;c->has_selection=0;c->selected_index=0u;
 c->last_status=NUSANTARA_ARM64_FM_OK;return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_controller_init_v1(
 nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_store_t *s,const char *dir) {
 size_t n;
 if(!c||!s||!dir)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 n=strlen(dir);if(n==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX)
  return NUSANTARA_ARM64_FM_INVALID_PATH;
 memset(c,0,sizeof(*c));c->store=s;memcpy(c->current_directory,dir,n+1u);
 return nusantara_arm64_fm_controller_refresh_v1(c);
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_controller_select_v1(
 nusantara_arm64_fm_controller_t *c,size_t index) {
 if(!c||index>=c->item_count)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 c->selected_index=index;c->has_selection=1;
 return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_controller_dispatch_v1(
 nusantara_arm64_fm_controller_t *c,nusantara_arm64_fm_action_t action,
 const char *destination_directory,const char *new_name) {
 nusantara_arm64_fm_status_t st;char destination[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 char basename[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];const char *slash;size_t n;
 const char *source;
 if(!c||!c->store||!c->has_selection||c->selected_index>=c->item_count)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 source=c->items[c->selected_index].path;
 slash=strrchr(source,'/');if(!slash)return NUSANTARA_ARM64_FM_INVALID_PATH;
 n=strlen(slash+1u);if(n>=sizeof(basename))return NUSANTARA_ARM64_FM_INVALID_PATH;
 memcpy(basename,slash+1u,n+1u);
 switch(action) {
 case NUSANTARA_ARM64_FM_ACTION_COPY:
 case NUSANTARA_ARM64_FM_ACTION_MOVE:
  if(!destination_directory||!valid_directory(c->store,destination_directory))
   return NUSANTARA_ARM64_FM_NOT_FOUND;
  st=make_destination(destination_directory,basename,destination,sizeof(destination));
  if(st==NUSANTARA_ARM64_FM_OK) {
   if(action==NUSANTARA_ARM64_FM_ACTION_COPY)
    st=nusantara_arm64_fm_copy_file_v1(c->store,source,destination);
   else st=nusantara_arm64_fm_move_file_v1(c->store,source,destination);
  }
  break;
 case NUSANTARA_ARM64_FM_ACTION_RENAME:
  st=nusantara_arm64_fm_rename_file_v1(c->store,source,new_name);break;
 case NUSANTARA_ARM64_FM_ACTION_DELETE:
  st=nusantara_arm64_fm_delete_file_v1(c->store,source);break;
 default: st=NUSANTARA_ARM64_FM_INVALID_ARGUMENT;break;
 }
 c->last_status=st;
 if(st==NUSANTARA_ARM64_FM_OK) {
  nusantara_arm64_fm_status_t refresh=nusantara_arm64_fm_controller_refresh_v1(c);
  if(refresh!=NUSANTARA_ARM64_FM_OK)c->last_status=refresh;
 }
 return c->last_status;
}
