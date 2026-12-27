#include "09-initramfs-newc.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t archive[4096];static size_t used;
static void hexfield(uint32_t value,uint8_t*out){static const char h[]="0123456789abcdef";for(size_t i=0;i<8u;++i)out[i]=(uint8_t)h[(value>>(28u-(unsigned)i*4u))&15u];}
static void align(void){while((used&3u)!=0u)archive[used++]=0u;}
static void add(const char*name,uint32_t mode,uint32_t nlink,const void*data,size_t size){
 uint32_t f[13]={1u,mode,1000u,1000u,nlink,1u,(uint32_t)size,0u,0u,0u,0u,(uint32_t)strlen(name)+1u,0u};
 memcpy(archive+used,"070701",6u);used+=6u;
 for(size_t i=0;i<13u;++i){hexfield(f[i],archive+used);used+=8u;}
 memcpy(archive+used,name,strlen(name)+1u);used+=strlen(name)+1u;align();
 if(size){memcpy(archive+used,data,size);used+=size;}align();
}
static int visit(void*ctx,const nus_initramfs_newc_entry*e){
 size_t *count=(size_t*)ctx;assert(e->path_length>0u);
 if(e->path_length==3u&&memcmp(e->path,"bin",3u)==0)assert(e->kind==NUS_INITRAMFS_NEWC_DIRECTORY);
 if(e->path_length==6u&&memcmp(e->path,"bin/os",6u)==0)assert(e->size==4u&&memcmp(e->data,"NUSA",4u)==0);
 ++*count;return 0;
}
static void finish(void){add("TRAILER!!!",0u,1u,0,0u);}
int main(void){
 size_t count=0u;nus_initramfs_newc_stats stats;
 add("bin",0040755u,2u,0,0u);add("bin/os",0100755u,1u,"NUSA",4u);finish();
 assert(nus_initramfs_newc_walk(archive,used,visit,&count,&stats)==NUS_INITRAMFS_NEWC_OK);
 assert(count==2u&&stats.entries==2u&&stats.directories==1u&&stats.regular_files==1u&&stats.file_bytes==4u);
 nus_initramfs_newc_stats unchanged=stats;
 size_t callbacks_before=count;
 assert(nus_initramfs_newc_walk(archive,used-1u,visit,&count,&stats)==NUS_INITRAMFS_NEWC_TRAILER);
 assert(count==callbacks_before);
 assert(memcmp(&stats,&unchanged,sizeof stats)==0);
 used=0u;add("abc",0100644u,1u,"x",1u);finish();
 archive[114]=0x7fu;
 callbacks_before=count;
 assert(nus_initramfs_newc_walk(archive,used,visit,&count,&stats)==NUS_INITRAMFS_NEWC_TRUNCATED);
 assert(count==callbacks_before);
 used=0u;add("a",0100644u,1u,"x",1u);finish();
 /* Header(110)+name("a\\0")+padding(0): data starts at byte 112. */
 archive[113]=0x7fu;
 callbacks_before=count;
 assert(nus_initramfs_newc_walk(archive,used,visit,&count,&stats)==NUS_INITRAMFS_NEWC_TRUNCATED);
 assert(count==callbacks_before);
 used=0u;add("../escape",0100644u,1u,"x",1u);finish();
 assert(nus_initramfs_newc_walk(archive,used,visit,&count,&stats)==NUS_INITRAMFS_NEWC_PATH);
 used=0u;add("a",0100644u,1u,"x",1u);add("A",0100644u,1u,"y",1u);finish();
 assert(nus_initramfs_newc_walk(archive,used,visit,&count,&stats)==NUS_INITRAMFS_NEWC_ORDER);
 used=0u;add("link",0120777u,1u,"target",6u);finish();
 assert(nus_initramfs_newc_walk(archive,used,visit,&count,&stats)==NUS_INITRAMFS_NEWC_TYPE);
 used=0u;add("a",0100644u,2u,"x",1u);finish();
 assert(nus_initramfs_newc_walk(archive,used,visit,&count,&stats)==NUS_INITRAMFS_NEWC_TYPE);
 puts("[LULUS] Phase 644: newc archive bounds, paths, ordering, file types, callback and output atomicity.");
 return 0;
}
