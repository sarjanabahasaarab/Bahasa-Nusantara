/* SPDX-License-Identifier: Apache-2.0 */
#include "file-manager-directory-tx-v1.h"
#include <string.h>
static int path_ok(const char *p){
 size_t n,i,start=1u;if(!p||p[0]!='/'||(n=strlen(p))==0u||n>=NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX)return 0;
 if(n==1u)return 1;
 for(i=1u;i<=n;i++){char ch=p[i];if(ch=='/'||ch=='\0'){size_t z=i-start;
 if(z==0u||(z==1u&&p[start]=='.')||(z==2u&&p[start]=='.'&&p[start+1u]=='.'))return 0;
 if(ch=='\0')return 1;start=i+1u;
 }else if(ch=='\\'||ch==':'||ch<32)return 0;}return 0;
}
static size_t find(const nusantara_arm64_fm_store_t*s,const char*p){size_t i;for(i=0;i<s->count;i++)if(strcmp(s->entries[i].path,p)==0)return i;return s->count;}
static int descendant(const char *p,const char *dir){size_t n=strlen(dir);return strncmp(p,dir,n)==0&&p[n]=='/';}
static int valid_store(const nusantara_arm64_fm_store_t*s){
 size_t i,j;if(!s||s->count==0u||s->count>NUSANTARA_ARM64_FILE_MANAGER_STORE_MAX||
 strcmp(s->entries[0].path,"/")||s->entries[0].kind!=NUSANTARA_ARM64_FM_DIRECTORY)return 0;
 for(i=0;i<s->count;i++){if(!path_ok(s->entries[i].path)||
 (s->entries[i].kind!=NUSANTARA_ARM64_FM_DIRECTORY&&s->entries[i].kind!=NUSANTARA_ARM64_FM_FILE)||
 (s->entries[i].kind==NUSANTARA_ARM64_FM_DIRECTORY&&s->entries[i].size_bytes!=0u))return 0;
 for(j=0;j<i;j++)if(!strcmp(s->entries[i].path,s->entries[j].path))return 0;}
 return 1;
}
static nusantara_arm64_fm_dir_tx_status_t parent_ok(const nusantara_arm64_fm_store_t*s,const char*p){
 char parent[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];size_t n=strlen(p),i=n,k;
 while(i>1u&&p[i-1u]!='/')--i;
 if(i==1u)strcpy(parent,"/");else{memcpy(parent,p,i-1u);parent[i-1u]='\0';}
 k=find(s,parent);return k<s->count&&s->entries[k].kind==NUSANTARA_ARM64_FM_DIRECTORY?NUSANTARA_ARM64_FM_DIR_TX_OK:NUSANTARA_ARM64_FM_DIR_TX_NOT_FOUND;
}
static nusantara_arm64_fm_dir_tx_status_t commit_candidate(nusantara_arm64_fm_directory_tx_t*t,nusantara_arm64_fm_store_t*c){
 if(t->commit(t->context,c)!=0)return NUSANTARA_ARM64_FM_DIR_TX_COMMIT_FAILED;*t->store=*c;return NUSANTARA_ARM64_FM_DIR_TX_OK;
}
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_tx_init_v1(nusantara_arm64_fm_directory_tx_t*t,nusantara_arm64_fm_store_t*s,nusantara_arm64_fm_dir_commit_fn_v1 fn,void*ctx){
 if(!t||!s||!fn||!valid_store(s))return NUSANTARA_ARM64_FM_DIR_TX_INVALID_ARGUMENT;t->store=s;t->commit=fn;t->context=ctx;return NUSANTARA_ARM64_FM_DIR_TX_OK;
}
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_rename_v1(nusantara_arm64_fm_directory_tx_t*t,const char*src,const char*name){
 size_t i,n,slash=0,j;char dst[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 if(!t||!t->store||!src||!name)return NUSANTARA_ARM64_FM_DIR_TX_INVALID_ARGUMENT;
 if(!path_ok(src)||!name[0]||strchr(name,'/')||strchr(name,'\\')||strchr(name,':')||!strcmp(name,".")||!strcmp(name,".."))return NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH;
 i=find(t->store,src);if(i==t->store->count)return NUSANTARA_ARM64_FM_DIR_TX_NOT_FOUND;
 if(t->store->entries[i].kind!=NUSANTARA_ARM64_FM_DIRECTORY)return NUSANTARA_ARM64_FM_DIR_TX_NOT_DIRECTORY;
 if(i==0u)return NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH;
 n=strlen(src);for(j=0;j<n;j++)if(src[j]=='/')slash=j;
 if(slash==0u)strcpy(dst,"/");else{memcpy(dst,src,slash);dst[slash]='\0';}
 if(slash==0u)strncat(dst,name,sizeof(dst)-2u);else{strncat(dst,"/",sizeof(dst)-strlen(dst)-1u);strncat(dst,name,sizeof(dst)-strlen(dst)-1u);}
 return nusantara_arm64_fm_directory_move_v1(t,src,dst);
}
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_move_v1(nusantara_arm64_fm_directory_tx_t*t,const char*src,const char*dst){
 nusantara_arm64_fm_store_t c;size_t i,j,oldn,newn;char replacement[NUSANTARA_ARM64_FILE_MANAGER_PATH_MAX];
 nusantara_arm64_fm_dir_tx_status_t st;
 if(!t||!t->store||!src||!dst)return NUSANTARA_ARM64_FM_DIR_TX_INVALID_ARGUMENT;
 if(!path_ok(src)||!path_ok(dst)||!strcmp(src,"/")||!strcmp(dst,"/"))return NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH;
 i=find(t->store,src);if(i==t->store->count)return NUSANTARA_ARM64_FM_DIR_TX_NOT_FOUND;
 if(t->store->entries[i].kind!=NUSANTARA_ARM64_FM_DIRECTORY)return NUSANTARA_ARM64_FM_DIR_TX_NOT_DIRECTORY;
 if(!strcmp(src,dst))return NUSANTARA_ARM64_FM_DIR_TX_OK;
 if(descendant(dst,src))return NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH;
 st=parent_ok(t->store,dst);if(st!=NUSANTARA_ARM64_FM_DIR_TX_OK)return st;
 if(find(t->store,dst)<t->store->count)return NUSANTARA_ARM64_FM_DIR_TX_CONFLICT;
 c=*t->store;oldn=strlen(src);newn=strlen(dst);
 for(j=0;j<c.count;j++)if(j==i||descendant(c.entries[j].path,src)){
  size_t tail=strlen(c.entries[j].path)-oldn;
  if(newn+tail>=sizeof(c.entries[j].path))return NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH;
  memcpy(replacement,dst,newn);memcpy(replacement+newn,c.entries[j].path+oldn,tail+1u);
  if(find(&c,replacement)<c.count && strcmp(c.entries[j].path,replacement)!=0)return NUSANTARA_ARM64_FM_DIR_TX_CONFLICT;
  strcpy(c.entries[j].path,replacement);
 }
 for(i=0;i<c.count;i++)for(j=0;j<i;j++)if(!strcmp(c.entries[i].path,c.entries[j].path))return NUSANTARA_ARM64_FM_DIR_TX_CONFLICT;
 return commit_candidate(t,&c);
}
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_delete_empty_v1(nusantara_arm64_fm_directory_tx_t*t,const char*p){
 nusantara_arm64_fm_store_t c;size_t i,j;if(!t||!t->store||!p)return NUSANTARA_ARM64_FM_DIR_TX_INVALID_ARGUMENT;
 if(!path_ok(p)||!strcmp(p,"/"))return NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH;
 i=find(t->store,p);if(i==t->store->count)return NUSANTARA_ARM64_FM_DIR_TX_NOT_FOUND;
 if(t->store->entries[i].kind!=NUSANTARA_ARM64_FM_DIRECTORY)return NUSANTARA_ARM64_FM_DIR_TX_NOT_DIRECTORY;
 for(j=0;j<t->store->count;j++)if(descendant(t->store->entries[j].path,p))return NUSANTARA_ARM64_FM_DIR_TX_NOT_EMPTY;
 c=*t->store;if(i+1u<c.count)memmove(&c.entries[i],&c.entries[i+1u],(c.count-i-1u)*sizeof(c.entries[0]));
 --c.count;memset(&c.entries[c.count],0,sizeof(c.entries[0]));return commit_candidate(t,&c);
}
/* Remove a directory subtree from a staged copy, then commit exactly once. */
nusantara_arm64_fm_dir_tx_status_t nusantara_arm64_fm_directory_delete_recursive_v1(
 nusantara_arm64_fm_directory_tx_t*t,const char*p){
 nusantara_arm64_fm_store_t c;size_t i,j,out=0u;
 if(!t||!t->store||!p)return NUSANTARA_ARM64_FM_DIR_TX_INVALID_ARGUMENT;
 if(!path_ok(p)||!strcmp(p,"/"))return NUSANTARA_ARM64_FM_DIR_TX_INVALID_PATH;
 i=find(t->store,p);if(i==t->store->count)return NUSANTARA_ARM64_FM_DIR_TX_NOT_FOUND;
 if(t->store->entries[i].kind!=NUSANTARA_ARM64_FM_DIRECTORY)return NUSANTARA_ARM64_FM_DIR_TX_NOT_DIRECTORY;
 c=*t->store;
 for(j=0u;j<c.count;j++){
  if(j==i||descendant(c.entries[j].path,p))continue;
  if(out!=j)c.entries[out]=c.entries[j];
  ++out;
 }
 if(out==c.count)return NUSANTARA_ARM64_FM_DIR_TX_NOT_FOUND;
 memset(&c.entries[out],0,(c.count-out)*sizeof(c.entries[0]));
 c.count=out;
 return commit_candidate(t,&c);
}
