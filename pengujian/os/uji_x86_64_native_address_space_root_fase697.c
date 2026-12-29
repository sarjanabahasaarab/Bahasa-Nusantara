#include <assert.h>
#include <stdint.h>
#include <string.h>
#include "../../src/runtime/os/arch/x86_64/native-address-space-root.h"
typedef struct fixture {uint64_t tr,ar,te[512],ae[512];int released,fail;} fixture;
static int ptr(void*c,uint64_t p,uint64_t**o){fixture*f=c;if(p==f->tr)*o=f->te;else if(p==f->ar)*o=f->ae;else return -1;return 0;}
static int alloc(void*c,uint64_t*p,uint64_t**o){fixture*f=c;*p=f->ar;*o=f->ae;return 0;}
static int release(void*c,uint64_t p){fixture*f=c;assert(p==f->ar);if(f->fail)return -1;f->released++;return 0;}
static int inv(void*c,uint64_t v){(void)c;(void)v;return 0;}
int main(void){fixture f;nus_x86_64_page_table_ops o;nus_x86_64_native_root_manager m;uint64_t root=0;
 memset(&f,0,sizeof(f));memset(&o,0,sizeof(o));memset(&m,0,sizeof(m));
 f.tr=0x1000;f.ar=0x2000;f.te[511]=0x3001;
 o.context=&f;o.table_pointer=ptr;o.allocate_table=alloc;o.release_table=release;o.invalidate_page_sync=inv;
 assert(nus_x86_64_native_root_manager_init(&m,&o,f.tr,48)==0);
 assert(nus_x86_64_native_root_create(&m,7,&root)==0&&root==f.ar);
 assert(f.ae[0]==0u&&f.ae[255]==0u&&f.ae[511]==f.te[511]);
 assert(nus_x86_64_native_root_create(&m,8,&root)!=0);
 assert(nus_x86_64_native_root_destroy(&m,7,root)==0&&f.released==1);
 assert(nus_x86_64_native_root_destroy(&m,7,root)!=0);
 f.te[256]=0x4007;assert(nus_x86_64_native_root_create(&m,9,&root)!=0);
 return 0;}
