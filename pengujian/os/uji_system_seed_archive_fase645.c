#include "09-initramfs-newc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
static int visit(void *context,const nus_initramfs_newc_entry *entry){
 size_t *count=(size_t*)context;
 assert(entry->path_length>0u);
 if(entry->path_length==19u){const char expected[]="etc/nusantara-release";(void)expected;}
 ++*count;return 0;
}
int main(int argc,char **argv){
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);
 assert(fseek(f,0,SEEK_END)==0);long n=ftell(f);assert(n>0);
 assert(fseek(f,0,SEEK_SET)==0);unsigned char *bytes=(unsigned char*)malloc((size_t)n);assert(bytes);
 assert(fread(bytes,1u,(size_t)n,f)==(size_t)n);assert(fclose(f)==0);
 size_t count=0u;nus_initramfs_newc_stats stats={0};
 assert(nus_initramfs_newc_walk(bytes,(size_t)n,visit,&count,&stats)==NUS_INITRAMFS_NEWC_OK);
 assert(count==stats.entries&&count>=5u&&stats.regular_files>=3u&&stats.directories>=2u);
 assert(stats.archive_bytes_consumed==(size_t)n);
 free(bytes);puts("[LULUS] Phase 645: generated system seed accepted by freestanding newc parser.");return 0;
}
