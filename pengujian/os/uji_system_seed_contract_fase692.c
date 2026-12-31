#include "09-initramfs-rofs.h"
#include "09-system-seed-contract.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static uint8_t archive[4096];
static size_t used;
static uint8_t init_elf[120];
static const char release_data[] =
 "NAMA=NUSANTARA OS\nVERSI=0.1.0-dev\nBAHASA=Indonesia\nFORMAT_ROOTFS=NUSFS-v3\nSTATUS=INIT-ELF-PREPARED-NOT-LAUNCHED\n";
static const char boot_data[] =
 "NUSANTARA OS\nBerkas ini menyatakan native init ELF64 disiapkan; kernel belum meluncurkannya.\n";
static void put16(uint8_t *p,uint16_t v){p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void put32(uint8_t *p,uint32_t v){for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(v>>(8*i));}
static void put64(uint8_t *p,uint64_t v){for(unsigned i=0;i<8;i++)p[i]=(uint8_t)(v>>(8*i));}
static void make_elf(void){
 memset(init_elf,0,sizeof init_elf);init_elf[0]=0x7f;init_elf[1]='E';init_elf[2]='L';init_elf[3]='F';
 init_elf[4]=2;init_elf[5]=1;init_elf[6]=1;put16(init_elf+16,2);put16(init_elf+18,62);
 put32(init_elf+20,1);put64(init_elf+24,0x400076);put64(init_elf+32,64);
 put16(init_elf+52,64);put16(init_elf+54,56);put16(init_elf+56,1);
 put32(init_elf+64,1);put32(init_elf+68,5);put64(init_elf+72,0);
 put64(init_elf+80,0x400000);put64(init_elf+96,sizeof init_elf);put64(init_elf+104,sizeof init_elf);put64(init_elf+112,0x1000);
 init_elf[120-1]=0xc3;
}
static void append(const char *name,uint32_t mode,const void *data,uint32_t size,uint32_t ino,uint32_t nlink){
 char header[111];uint32_t fields[13]={ino,mode,0u,0u,nlink,0u,size,0u,0u,0u,0u,(uint32_t)strlen(name)+1u,0u};
 int n=snprintf(header,sizeof header,"070701%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x%08x",fields[0],fields[1],fields[2],fields[3],fields[4],fields[5],fields[6],fields[7],fields[8],fields[9],fields[10],fields[11],fields[12]);
 assert(n==110);memcpy(archive+used,header,110);used+=110;memcpy(archive+used,name,strlen(name)+1);used+=strlen(name)+1;
 while((used&3u)!=0u) archive[used++]=0;\n if(size){memcpy(archive+used,data,size);used+=size;}\n while((used&3u)!=0u) archive[used++]=0;
}
static void build(int valid_locale,int valid_init){
 static const char good_locale[]="LANG=id_ID.UTF-8\n",bad_locale[]="LANG=en_US.UTF-8\n";
 const char *locale=valid_locale?good_locale:bad_locale;used=0;memset(archive,0,sizeof archive);make_elf();
 append("etc",0040755u,0,0,1,2);append("etc/locale.conf",0100644u,locale,(uint32_t)strlen(locale),2,1);
 append("etc/nusantara-release",0100644u,release_data,sizeof release_data-1,3,1);
 append("init",valid_init?0100755u:0100644u,init_elf,sizeof init_elf,4,1);
 append("usr",0040755u,0,0,5,2);append("usr/share",0040755u,0,0,6,2);
 append("usr/share/nusantara",0040755u,0,0,7,2);
 append("usr/share/nusantara/boot-status.txt",0100644u,boot_data,sizeof boot_data-1,8,1);
 append("TRAILER!!!",0,0,0,9,1);
}
int main(void){
 build(1,1);assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_OK);
 assert(nus_system_seed_validate()==NUS_SYSTEM_SEED_OK);
 build(0,1);assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_OK);
 assert(nus_system_seed_validate()==NUS_SYSTEM_SEED_CONTENT_INVALID);
 build(1,0);assert(nus_initramfs_rofs_mount(archive,used)==NUS_INITRAMFS_ROFS_OK);
 assert(nus_system_seed_validate()==NUS_SYSTEM_SEED_INIT_INVALID);
 puts("[LULUS] Phase 725: seed metadata and executable static ELF64 x86_64 /init validation; no launch claim.");
 return 0;
}
