/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-operations-v1.h"
#include <string.h>
static int valid_path(const char *p) {
 size_t i,start=1u,n;
 if(!p||p[0]!='/')return 0;
 n=strlen(p);if(n==1u)return 1;
 if(n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX)return 0;
 for(i=1u;i<=n;i++) {
  char c=p[i];
  if(c=='/'||c=='\0') {
   size_t len=i-start;
   if(len==0u||(len==1u&&p[start]=='.')||
      (len==2u&&p[start]=='.'&&p[start+1u]=='.'))return 0;
   if(c=='\0')return 1;
   start=i+1u;
  } else if(c=='\\'||c==':'||c<32) return 0;
 }
 return 0;
}
static int valid_name(const char *name) {
 size_t i,n;
 if(!name)return 0;
 n=strlen(name);
 if(n==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX||
    (n==1u&&name[0]=='.')||(n==2u&&name[0]=='.'&&name[1]=='.'))return 0;
 for(i=0u;i<n;i++)
  if(name[i]=='/'||name[i]=='\\'||name[i]==':'||name[i]<32)return 0;
 return 1;
}
static size_t find_entry(const nusantara_arm64_fm_store_t *s,const char *p) {
 size_t i;
 for(i=0u;i<s->count;i++)if(strcmp(s->entries[i].path,p)==0)return i;
 return s->count;
}
static int parent_exists(const nusantara_arm64_fm_store_t *s,const char *p) {
 char parent[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 size_t n=strlen(p),i=n;
 while(i>1u&&p[i-1u]!='/')--i;
 if(i==1u)parent[0]='/';
 else {memcpy(parent,p,i-1u);parent[i-1u]='\0';}
 {
  size_t at=find_entry(s,parent);
  return at<s->count&&s->entries[at].kind==NUSANTARA_ARM64_FM_DIRECTORY;
 }
}
static nusantara_arm64_fm_status_t validate_store(const nusantara_arm64_fm_store_t *s) {
 size_t i,j;
 if(!s||s->count==0u||s->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||
    strcmp(s->entries[0].path,"/")!=0||
    s->entries[0].kind!=NUSANTARA_ARM64_FM_DIRECTORY||s->entries[0].size_bytes!=0u)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 for(i=0u;i<s->count;i++) {
  if(!valid_path(s->entries[i].path)||
     (s->entries[i].kind!=NUSANTARA_ARM64_FM_DIRECTORY&&
      s->entries[i].kind!=NUSANTARA_ARM64_FM_FILE)||
     (s->entries[i].kind==NUSANTARA_ARM64_FM_DIRECTORY&&s->entries[i].size_bytes!=0u))
   return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
  for(j=0u;j<i;j++)if(strcmp(s->entries[i].path,s->entries[j].path)==0)
   return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
  if(i>0u&&!parent_exists(s,s->entries[i].path))
   return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 }
 return NUSANTARA_ARM64_FM_OK;
}
static nusantara_arm64_fm_status_t get_file(
 const nusantara_arm64_fm_store_t *s,const char *path,size_t *index) {
 size_t i;
 if(!valid_path(path))return NUSANTARA_ARM64_FM_INVALID_PATH;
 i=find_entry(s,path);
 if(i==s->count)return NUSANTARA_ARM64_FM_NOT_FOUND;
 if(s->entries[i].kind!=NUSANTARA_ARM64_FM_FILE)return NUSANTARA_ARM64_FM_NOT_FILE;
 *index=i;return NUSANTARA_ARM64_FM_OK;
}
static nusantara_arm64_fm_status_t check_destination(
 const nusantara_arm64_fm_store_t *s,const char *path) {
 if(!valid_path(path)||strcmp(path,"/")==0)return NUSANTARA_ARM64_FM_INVALID_PATH;
 if(find_entry(s,path)<s->count)return NUSANTARA_ARM64_FM_ALREADY_EXISTS;
 if(!parent_exists(s,path))return NUSANTARA_ARM64_FM_NOT_FOUND;
 return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_store_init_v1(
 nusantara_arm64_fm_store_t *s) {
 if(!s)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 memset(s,0,sizeof(*s));strcpy(s->entries[0].path,"/");
 s->entries[0].kind=NUSANTARA_ARM64_FM_DIRECTORY;s->count=1u;
 return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_add_entry_v1(
 nusantara_arm64_fm_store_t *s,const char *path,
 nusantara_arm64_fm_kind_t kind,uint64_t size) {
 nusantara_arm64_fm_status_t st;
 if(!s||!path)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 st=validate_store(s);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 if(!valid_path(path)||strcmp(path,"/")==0)return NUSANTARA_ARM64_FM_INVALID_PATH;
 if(kind!=NUSANTARA_ARM64_FM_DIRECTORY&&kind!=NUSANTARA_ARM64_FM_FILE)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 if(kind==NUSANTARA_ARM64_FM_DIRECTORY&&size!=0u)
  return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 if(s->count>=NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX)return NUSANTARA_ARM64_FM_NO_SPACE;
 st=check_destination(s,path);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 strcpy(s->entries[s->count].path,path);
 s->entries[s->count].kind=kind;s->entries[s->count].size_bytes=size;
 ++s->count;return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_copy_file_v1(
 nusantara_arm64_fm_store_t *s,const char *source,const char *destination) {
 nusantara_arm64_fm_status_t st;size_t i;
 if(!s)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 st=validate_store(s);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 st=get_file(s,source,&i);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 st=check_destination(s,destination);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 if(s->count>=NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX)return NUSANTARA_ARM64_FM_NO_SPACE;
 strcpy(s->entries[s->count].path,destination);
 s->entries[s->count].kind=NUSANTARA_ARM64_FM_FILE;
 s->entries[s->count].size_bytes=s->entries[i].size_bytes;
 ++s->count;return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_move_file_v1(
 nusantara_arm64_fm_store_t *s,const char *source,const char *destination) {
 nusantara_arm64_fm_status_t st;size_t i;
 if(!s)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 st=validate_store(s);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 st=get_file(s,source,&i);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 if(strcmp(source,destination)==0)return NUSANTARA_ARM64_FM_OK;
 st=check_destination(s,destination);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 strcpy(s->entries[i].path,destination);return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_rename_file_v1(
 nusantara_arm64_fm_store_t *s,const char *source,const char *name) {
 nusantara_arm64_fm_status_t st;size_t i,n,slash=0u,j;char target[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 if(!s||!name)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 st=validate_store(s);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 st=get_file(s,source,&i);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 if(!valid_name(name))return NUSANTARA_ARM64_FM_INVALID_PATH;
 n=strlen(source);for(j=0u;j<n;j++)if(source[j]=='/')slash=j;
 if(slash==0u)target[0]='/';
 else {memcpy(target,source,slash);target[slash]='\0';}
 if(slash==0u)strncat(target,name,sizeof(target)-2u);
 else {strncat(target,"/",sizeof(target)-strlen(target)-1u);strncat(target,name,sizeof(target)-strlen(target)-1u);}
 if(strcmp(source,target)==0)return NUSANTARA_ARM64_FM_OK;
 st=check_destination(s,target);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 strcpy(s->entries[i].path,target);return NUSANTARA_ARM64_FM_OK;
}
nusantara_arm64_fm_status_t nusantara_arm64_fm_delete_file_v1(
 nusantara_arm64_fm_store_t *s,const char *path) {
 nusantara_arm64_fm_status_t st;size_t i;
 if(!s)return NUSANTARA_ARM64_FM_INVALID_ARGUMENT;
 st=validate_store(s);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 st=get_file(s,path,&i);if(st!=NUSANTARA_ARM64_FM_OK)return st;
 if(i+1u<s->count)memmove(&s->entries[i],&s->entries[i+1u],
   (s->count-i-1u)*sizeof(s->entries[0]));
 --s->count;memset(&s->entries[s->count],0,sizeof(s->entries[0]));
 return NUSANTARA_ARM64_FM_OK;
}
