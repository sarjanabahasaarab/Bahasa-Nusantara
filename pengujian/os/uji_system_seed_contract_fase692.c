#include "09-initramfs-rofs.h"
#include "09-system-seed-contract.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint8_t archive[4096];
static size_t used;
static const char release_data[] =
 "NAMA=NUSANTARA OS\nVERSI=0.1.0-dev\nBAHASA=Indonesia\nFORMAT_ROOTFS=NUSFS-v3\nSTATUS=SEED-METADATA-ONLY\n";
static const char boot_data[] =
 "NUSANTARA OS\nMedia boot x86_64.\nBerkas ini adalah metadata seed sistem untuk pengujian integrasi boot.\n";
static void append(const char *name,uint32_t mode,const char *data,uint32_t size,uint32_t ino,uint32_t nlink){
 char header[111];
 uint32_t fields[13]={ino,mode,0u,0u,nlink,0u,size,0u,0u,0u,0u,(uint32_t)strlen(name)+1u,0u};
 int n=snprintf(header,sizeof header,"070701%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x",
 fields[0],fields[1],fields[2],fields[3],fields[4],fields[5],fields[6],fields[7],fields[8],fields[9],fields[10],fields[11],fields[12]);
 assert(n==110); memcpy(archive+used,header,110u);used+=110u;
 memcpy(archive+used,name,strlen(name)+1u);used+=strlen(name)+1u;
 while((used&3u)!=0u)archive[used++]=0u;
 if(size){memcpy(archive+used,data,size);used+=size;}
 while((used&3u)!=0u)archive[used++]=0u;
}
static void build(int valid_locale){
 static const char good_locale[]="LANG=id_ID.UTF-8\n";
 static const char bad_locale[]="LANG=en_US.UTF-8\n";
 const char *locale=valid_locale?good_locale:bad_locale;
 used=0u;memset(archive,0,sizeof archive);
 append("etc",0040755u,"",0u,1u,2u);
 append("etc/locale.conf",0100644u,locale,(uint32_t)strlen(locale),2u,1u);
 append("etc/nusantara-release",0100644u,release_data,(uint32_t)(sizeof release_data-1u),3u,1u);
 append("usr",0040755u,"",0u,4u,2u);
 append("usr/share",0040755u,"",0u,5u,2u);
 append("usr/share/nusantara",0040755u,"",0u,6u,2u);
 append("usr/share/nusantara/boot-status.txt",0100644u,boot_data,(uint32_t)(sizeof boot_data-1u),7u,1u);
 append("TRAILER!!!",0u,"",0u,8u,1u);
}
int main(void){
 build(1);
 assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_OK);
 assert(nus_system_seed_validate()==NUS_SYSTEM_SEED_OK);
 build(0);
 assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_OK);
 assert(nus_system_seed_validate()==NUS_SYSTEM_SEED_CONTENT_INVALID);
 puts("[LULUS] Phase 692: required system-seed directories, release identity, Indonesian locale and boot-status contract.");
 return 0;
}
