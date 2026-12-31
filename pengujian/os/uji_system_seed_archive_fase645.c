#include "09-initramfs-newc.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { size_t count; int init_seen; } check_state;
static int visit(void *context,const nus_initramfs_newc_entry *entry){
 check_state *state=(check_state*)context;
 assert(entry->path_length>0u);
 ++state->count;
 if(entry->path_length==4u && memcmp(entry->path,"init",4u)==0){
  assert(entry->kind==NUS_INITRAMFS_NEWC_REGULAR);
  assert((entry->mode&0111u)!=0u);
  assert(entry->size>=64u && entry->data!=0);
  assert(entry->data[0]==0x7fu && entry->data[1]=='E' &&
         entry->data[2]=='L' && entry->data[3]=='F');
  assert(entry->data[4]==2u && entry->data[5]==1u);
  state->init_seen=1;
 }
 return 0;
}
int main(int argc,char **argv){
 assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);
 assert(fseek(f,0,SEEK_END)==0);long n=ftell(f);assert(n>0);
 assert(fseek(f,0,SEEK_SET)==0);unsigned char *bytes=(unsigned char*)malloc((size_t)n);assert(bytes);
 assert(fread(bytes,1u,(size_t)n,f)==(size_t)n);assert(fclose(f)==0);
 check_state state={0u,0};nus_initramfs_newc_stats stats={0};
 assert(nus_initramfs_newc_walk(bytes,(size_t)n,visit,&state,&stats)==NUS_INITRAMFS_NEWC_OK);
 assert(state.count==stats.entries&&state.count>=5u&&stats.regular_files>=4u&&stats.directories>=2u);
 assert(state.init_seen==1);
 assert(stats.archive_bytes_consumed==(size_t)n);
 free(bytes);puts("[LULUS] Phase 725: generated newc seed contains executable ELF64 x86_64 /init.");
 return 0;
}
