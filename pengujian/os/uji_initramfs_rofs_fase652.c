#include "09-initramfs-rofs.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint8_t archive[2048];
static size_t used;
static void append(const char *name, uint32_t mode, const char *data, uint32_t size, uint32_t ino, uint32_t nlink) {
    char header[111];
    uint32_t fields[13] = {ino, mode, 0u, 0u, nlink, 0u, size, 0u, 0u, 0u, 0u, (uint32_t)strlen(name)+1u, 0u};
    int n = snprintf(header, sizeof header, "070701%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x",
        fields[0],fields[1],fields[2],fields[3],fields[4],fields[5],fields[6],fields[7],fields[8],fields[9],fields[10],fields[11],fields[12]);
    assert(n == 110);
    memcpy(archive+used,header,110u); used+=110u;
    memcpy(archive+used,name,strlen(name)+1u); used+=strlen(name)+1u;
    while ((used & 3u)!=0u) archive[used++]=0u;
    if (size != 0u) { memcpy(archive+used,data,size); used+=size; }
    while ((used & 3u)!=0u) archive[used++]=0u;
}
static void fixture(void) {
    used=0u; memset(archive,0,sizeof archive);
    append("meta",0040755u,"",0u,1u,2u);
    append("meta/build.txt",0100644u,"NUSANTARA",9u,2u,1u);
    append("TRAILER!!!",0u,"",0u,3u,1u);
}
static void fixture_orphan(void) {
    used=0u; memset(archive,0,sizeof archive);
    append("orphan/file.txt",0100644u,"x",1u,1u,1u);
    append("TRAILER!!!",0u,"",0u,2u,1u);
}
static void fixture_regular_parent(void) {
    used=0u; memset(archive,0,sizeof archive);
    append("meta",0100644u,"x",1u,1u,1u);
    append("meta/child.txt",0100644u,"y",1u,2u,1u);
    append("TRAILER!!!",0u,"",0u,3u,1u);
}
static void fixture_nested(void) {
    used=0u; memset(archive,0,sizeof archive);
    append("meta",0040755u,"",0u,1u,2u);
    append("meta/sub",0040755u,"",0u,2u,2u);
    append("meta/sub/build.txt",0100644u,"ok",2u,3u,1u);
    append("TRAILER!!!",0u,"",0u,4u,1u);
}
static void fixture_missing_nested_parent(void) {
    used=0u; memset(archive,0,sizeof archive);
    append("meta",0040755u,"",0u,1u,2u);
    append("meta/sub/build.txt",0100644u,"ok",2u,2u,1u);
    append("TRAILER!!!",0u,"",0u,3u,1u);
}
int main(void) {
    nus_initramfs_rofs_node node;
    nus_initramfs_rofs_dirent entries[2];
    size_t listed=0u;
    char output[16]={0}; size_t got=99u;
    fixture();
    assert(!nus_initramfs_rofs_is_mounted());
    assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_OK);
    assert(nus_initramfs_rofs_is_mounted());
    assert(nus_initramfs_rofs_entry_count()==2u);
    assert(nus_initramfs_rofs_readdir("/",entries,2u,&listed)==NUS_INITRAMFS_ROFS_OK);
    assert(listed==1u && entries[0].node.path_length==4u);
    assert(nus_initramfs_rofs_readdir("/meta",entries,2u,&listed)==NUS_INITRAMFS_ROFS_OK);
    assert(listed==1u && entries[0].node.kind==NUS_INITRAMFS_NEWC_REGULAR);
    assert(nus_initramfs_rofs_readdir("/meta/build.txt",entries,2u,&listed)==NUS_INITRAMFS_ROFS_NOT_REGULAR);
    assert(nus_initramfs_rofs_readdir("/missing",entries,2u,&listed)==NUS_INITRAMFS_ROFS_NOT_FOUND);
    assert(nus_initramfs_rofs_readdir("/meta",0,0u,&listed)==NUS_INITRAMFS_ROFS_CAPACITY);
    assert(listed==1u);
    assert(nus_initramfs_rofs_lookup("/",&node)==NUS_INITRAMFS_ROFS_OK);
    assert(node.kind==NUS_INITRAMFS_NEWC_DIRECTORY);
    assert(nus_initramfs_rofs_lookup("/meta",&node)==NUS_INITRAMFS_ROFS_OK);
    assert(node.kind==NUS_INITRAMFS_NEWC_DIRECTORY);
    assert(nus_initramfs_rofs_lookup("/meta/build.txt",&node)==NUS_INITRAMFS_ROFS_OK);
    assert(node.kind==NUS_INITRAMFS_NEWC_REGULAR && node.size==9u);
    assert(nus_initramfs_rofs_read("/meta/build.txt",0u,output,sizeof output,&got)==NUS_INITRAMFS_ROFS_OK);
    assert(got==9u && memcmp(output,"NUSANTARA",9u)==0);
    memset(output,0,sizeof output);
    assert(nus_initramfs_rofs_read("/meta/build.txt",4u,output,3u,&got)==NUS_INITRAMFS_ROFS_OK);
    assert(got==3u && memcmp(output,"NTA",3u)==0);
    assert(nus_initramfs_rofs_read("/meta/build.txt",10u,output,sizeof output,&got)==NUS_INITRAMFS_ROFS_RANGE);
    assert(got==0u);
    assert(nus_initramfs_rofs_read("/meta",0u,output,sizeof output,&got)==NUS_INITRAMFS_ROFS_NOT_REGULAR);
    assert(nus_initramfs_rofs_lookup("/meta/../meta/build.txt",&node)==NUS_INITRAMFS_ROFS_INVALID);
    assert(nus_initramfs_rofs_lookup("/meta//build.txt",&node)==NUS_INITRAMFS_ROFS_INVALID);
    assert(nus_initramfs_rofs_lookup("/meta/./build.txt",&node)==NUS_INITRAMFS_ROFS_INVALID);
    assert(nus_initramfs_rofs_lookup("/missing",&node)==NUS_INITRAMFS_ROFS_NOT_FOUND);
    assert(nus_initramfs_rofs_lookup("/",&node)==NUS_INITRAMFS_ROFS_OK);
    assert(node.kind==NUS_INITRAMFS_NEWC_DIRECTORY);
    fixture_orphan();
    assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_ARCHIVE);
    assert(!nus_initramfs_rofs_is_mounted());
    fixture_regular_parent();
    assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_ARCHIVE);
    assert(!nus_initramfs_rofs_is_mounted());
    fixture_missing_nested_parent();
    assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_ARCHIVE);
    assert(!nus_initramfs_rofs_is_mounted());
    fixture_nested();
    assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_OK);
    assert(nus_initramfs_rofs_readdir("/meta/sub",entries,2u,&listed)==NUS_INITRAMFS_ROFS_OK);
    assert(listed==1u && entries[0].node.path_length==18u);
    fixture();
    assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_OK);
    archive[0]='X';
    assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_ARCHIVE);
    assert(!nus_initramfs_rofs_is_mounted() && nus_initramfs_rofs_entry_count()==0u);
    assert(nus_initramfs_rofs_lookup("/",&node)==NUS_INITRAMFS_ROFS_NOT_MOUNTED);
    puts("[LULUS] Phase 652: read-only initramfs root view, directory enumeration, parent validation, bounded reads and fail-closed mount.");
    return 0;
}
