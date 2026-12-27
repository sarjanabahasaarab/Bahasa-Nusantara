#ifndef NUSANTARA_COMPONENT_09_INITRAMFS_MODULE_H
#define NUSANTARA_COMPONENT_09_INITRAMFS_MODULE_H
#include "09-initramfs-newc.h"
#include "09-multiboot2-module.h"
typedef int (*nus_initramfs_module_resolve_fn)(
 void *context,uint32_t physical_start,size_t length,const uint8_t **mapped_bytes);
typedef struct {
 nus_mb2_module module;
 nus_initramfs_newc_stats archive;
} nus_initramfs_module_report;
typedef enum {
 NUS_INITRAMFS_MODULE_OK=0,
 NUS_INITRAMFS_MODULE_INVALID=1,
 NUS_INITRAMFS_MODULE_DISCOVERY=2,
 NUS_INITRAMFS_MODULE_RESOLVE=3,
 NUS_INITRAMFS_MODULE_ARCHIVE=4
} nus_initramfs_module_result;
/*
 * Locate the named Multiboot2 module, resolve its entire physical byte range
 * through a caller-supplied validated mapping, and validate the newc archive.
 * The resolver must reject unreserved/unmapped ranges and return a stable,
 * read-only mapping for the duration of this call. Archive visitor callbacks
 * are invoked only after the parser has validated the entire archive.
 * The report is unchanged unless every stage succeeds.
 */
nus_initramfs_module_result nus_initramfs_module_validate(
 const void *multiboot_info,size_t multiboot_info_bytes,
 const char *module_name,nus_initramfs_module_resolve_fn resolve,
 void *resolve_context,nus_initramfs_newc_visit_fn visit,
 void *visit_context,nus_initramfs_module_report *report);
#endif
