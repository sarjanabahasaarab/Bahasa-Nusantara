#include "09-initramfs-module.h"
#include <stdint.h>
nus_initramfs_module_result nus_initramfs_module_validate(
 const void*multiboot_info,size_t multiboot_info_bytes,const char*module_name,
 nus_initramfs_module_resolve_fn resolve,void*resolve_context,
 nus_initramfs_newc_visit_fn visit,void*visit_context,
 nus_initramfs_module_report*report){
 nus_mb2_module module;
 nus_initramfs_module_report candidate;
 const uint8_t*archive=0;
 uint64_t length;
 nus_mb2_module_result discovered;
 nus_initramfs_newc_result parsed;
 if(!multiboot_info||!module_name||!resolve||!visit||!report)
  return NUS_INITRAMFS_MODULE_INVALID;
 discovered=nus_mb2_find_module(multiboot_info,multiboot_info_bytes,module_name,&module);
 if(discovered!=NUS_MB2_MODULE_OK)return NUS_INITRAMFS_MODULE_DISCOVERY;
 length=(uint64_t)module.physical_end-(uint64_t)module.physical_start;
 if(length==0u||length>SIZE_MAX)return NUS_INITRAMFS_MODULE_INVALID;
 if(resolve(resolve_context,module.physical_start,(size_t)length,&archive)!=0||
    archive==0)return NUS_INITRAMFS_MODULE_RESOLVE;
 parsed=nus_initramfs_newc_walk(archive,(size_t)length,visit,visit_context,&candidate.archive);
 if(parsed!=NUS_INITRAMFS_NEWC_OK)return NUS_INITRAMFS_MODULE_ARCHIVE;
 candidate.module=module;
 *report=candidate;
 return NUS_INITRAMFS_MODULE_OK;
}
