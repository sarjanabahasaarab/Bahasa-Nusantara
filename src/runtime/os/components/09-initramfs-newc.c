#include "09-initramfs-newc.h"
#include <string.h>
#define NEWC_HEADER_BYTES 110u
#define NEWC_FILE 0100000u
#define NEWC_DIRECTORY 0040000u

static int hex32(const uint8_t *p,uint32_t *out){
 uint32_t value=0u;
 for(size_t i=0u;i<8u;++i){
  uint8_t c=p[i];uint32_t digit;
  if(c>='0'&&c<='9')digit=(uint32_t)(c-'0');
  else if(c>='a'&&c<='f')digit=(uint32_t)(c-'a'+10);
  else if(c>='A'&&c<='F')digit=(uint32_t)(c-'A'+10);
  else return 0;
  value=(value<<4)|digit;
 }
 *out=value;
 return 1;
}
static int add_size(size_t a,size_t b,size_t *out){
 if(b>SIZE_MAX-a)return 0;
 *out=a+b;
 return 1;
}
static int align4(size_t value,size_t *out){
 if(value>SIZE_MAX-3u)return 0;
 *out=(value+3u)&~(size_t)3u;
 return 1;
}
static int zero_bytes(const uint8_t *bytes,size_t begin,size_t end){
 for(size_t i=begin;i<end;++i)if(bytes[i]!=0u)return 0;
 return 1;
}
static uint8_t fold(uint8_t c){return c>='A'&&c<='Z'?(uint8_t)(c+('a'-'A')):c;}
static int compare_folded(const char *a,size_t an,const char *b,size_t bn){
 size_t n=an<bn?an:bn;
 for(size_t i=0u;i<n;++i){
  uint8_t x=fold((uint8_t)a[i]),y=fold((uint8_t)b[i]);
  if(x<y)return -1;
  if(x>y)return 1;
 }
 return an<bn?-1:an>bn?1:0;
}
static int valid_path(const char *p,size_t n){
 size_t start=0u;
 if(!p||n==0u||n>NUS_INITRAMFS_NEWC_MAX_PATH||p[0]=='/'||p[n-1u]=='/')return 0;
 for(size_t i=0u;i<=n;++i){
  if(i<n&&(uint8_t)p[i]>=0x80u)return 0;
  if(i==n||p[i]=='/'){
   size_t length=i-start;
   if(length==0u||length>NUS_INITRAMFS_NEWC_MAX_COMPONENT||
      (length==1u&&p[start]=='.')||
      (length==2u&&p[start]=='.'&&p[start+1u]=='.'))return 0;
   for(size_t j=start;j<i;++j){
    uint8_t c=(uint8_t)p[j];
    if(!((c>='A'&&c<='Z')||(c>='a'&&c<='z')||
         (c>='0'&&c<='9')||c=='.'||c=='_'||c=='-'))return 0;
   }
   start=i+1u;
  }
 }
 return 1;
}

/*
 * A validation-only pass is always completed before a visitor is allowed to
 * observe entries. The second pass rechecks bounds while dispatching. Visitors
 * must treat archive-backed slices as read-only and must not mutate the archive.
 */
static nus_initramfs_newc_result walk_pass(
 const uint8_t *bytes,size_t archive_bytes,nus_initramfs_newc_visit_fn visit,
 void *context,nus_initramfs_newc_stats *stats_out){
 nus_initramfs_newc_stats candidate={0u,0u,0u,0u,0u};
 const char *previous=0;
 size_t previous_length=0u,offset=0u;
 int trailer_seen=0;
 while(offset<archive_bytes){
  uint32_t fields[13];
  size_t name_end,name_raw_end,name_aligned,data_start,data_end,data_aligned;
  if(archive_bytes-offset<NEWC_HEADER_BYTES)return NUS_INITRAMFS_NEWC_TRUNCATED;
  if(memcmp(bytes+offset,"070701",6u)!=0)return NUS_INITRAMFS_NEWC_HEADER;
  for(size_t i=0u;i<13u;++i)
   if(!hex32(bytes+offset+6u+i*8u,&fields[i]))return NUS_INITRAMFS_NEWC_HEADER;
  uint32_t mode=fields[1],nlink=fields[4],file_size=fields[6];
  uint32_t name_size=fields[11],check=fields[12];
  if(check!=0u||name_size<2u||name_size>NUS_INITRAMFS_NEWC_MAX_PATH+1u)
   return NUS_INITRAMFS_NEWC_HEADER;
  if(!add_size(offset,NEWC_HEADER_BYTES,&name_end)||
     !add_size(name_end,(size_t)name_size,&name_raw_end)||
     name_raw_end>archive_bytes||
     bytes[name_raw_end-1u]!=0u||
     memchr(bytes+name_end,0,(size_t)name_size-1u)!=0||
     !align4(name_raw_end,&name_aligned)||name_aligned>archive_bytes||
     !zero_bytes(bytes,name_raw_end,name_aligned))
   return NUS_INITRAMFS_NEWC_TRUNCATED;
  size_t path_length=(size_t)name_size-1u;
  const char *path=(const char*)(bytes+name_end);
  if(path_length==10u&&memcmp(path,"TRAILER!!!",10u)==0){
   if(file_size!=0u||!align4(name_raw_end,&offset)||offset>archive_bytes)
    return NUS_INITRAMFS_NEWC_TRAILER;
   trailer_seen=1;
   break;
  }
  if(!valid_path(path,path_length))return NUS_INITRAMFS_NEWC_PATH;
  if(candidate.entries>=NUS_INITRAMFS_NEWC_MAX_ENTRIES)return NUS_INITRAMFS_NEWC_LIMIT;
  if(previous&&compare_folded(previous,previous_length,path,path_length)>=0)
   return NUS_INITRAMFS_NEWC_ORDER;
  previous=path;
  previous_length=path_length;
  uint32_t type=mode&0170000u,permissions=mode&07777u;
  nus_initramfs_newc_entry entry;
  if(type==NEWC_DIRECTORY){
   if(file_size!=0u||nlink<2u||permissions!=0755u)return NUS_INITRAMFS_NEWC_TYPE;
   entry.kind=NUS_INITRAMFS_NEWC_DIRECTORY;
   ++candidate.directories;
  }else if(type==NEWC_FILE){
   if(nlink!=1u||(permissions!=0644u&&permissions!=0755u))return NUS_INITRAMFS_NEWC_TYPE;
   entry.kind=NUS_INITRAMFS_NEWC_REGULAR;
   ++candidate.regular_files;
  }else return NUS_INITRAMFS_NEWC_TYPE;
  if(!align4(name_aligned,&data_start)||data_start>archive_bytes||
     !add_size(data_start,(size_t)file_size,&data_end)||data_end>archive_bytes||
     !align4(data_end,&data_aligned)||data_aligned>archive_bytes||
     !zero_bytes(bytes,data_end,data_aligned))
   return NUS_INITRAMFS_NEWC_TRUNCATED;
  if(entry.kind==NUS_INITRAMFS_NEWC_REGULAR){
   if((uint64_t)file_size>UINT64_MAX-candidate.file_bytes)
    return NUS_INITRAMFS_NEWC_LIMIT;
   candidate.file_bytes+=(uint64_t)file_size;
  }
  entry.path=path;
  entry.path_length=path_length;
  entry.mode=permissions;
  entry.uid=fields[2];
  entry.gid=fields[3];
  entry.mtime=fields[5];
  entry.data=bytes+data_start;
  entry.size=(size_t)file_size;
  if(visit&&visit(context,&entry)!=0)return NUS_INITRAMFS_NEWC_CALLBACK;
  ++candidate.entries;
  offset=data_aligned;
 }
 if(!trailer_seen)return NUS_INITRAMFS_NEWC_TRAILER;
 if(!zero_bytes(bytes,offset,archive_bytes))return NUS_INITRAMFS_NEWC_TRAILER;
 candidate.archive_bytes_consumed=offset;
 *stats_out=candidate;
 return NUS_INITRAMFS_NEWC_OK;
}

nus_initramfs_newc_result nus_initramfs_newc_walk(
 const void *archive,size_t archive_bytes,nus_initramfs_newc_visit_fn visit,
 void *context,nus_initramfs_newc_stats *stats_out){
 const uint8_t *bytes=(const uint8_t*)archive;
 nus_initramfs_newc_stats validated={0u,0u,0u,0u,0u};
 nus_initramfs_newc_stats dispatched={0u,0u,0u,0u,0u};
 nus_initramfs_newc_result result;
 if(!bytes||!visit||!stats_out)return NUS_INITRAMFS_NEWC_INVALID;
 result=walk_pass(bytes,archive_bytes,0,0,&validated);
 if(result!=NUS_INITRAMFS_NEWC_OK)return result;
 result=walk_pass(bytes,archive_bytes,visit,context,&dispatched);
 if(result!=NUS_INITRAMFS_NEWC_OK)return result;
 *stats_out=dispatched;
 return NUS_INITRAMFS_NEWC_OK;
}
