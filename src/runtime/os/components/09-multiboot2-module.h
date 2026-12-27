#ifndef NUSANTARA_COMPONENT_09_MULTIBOOT2_MODULE_H
#define NUSANTARA_COMPONENT_09_MULTIBOOT2_MODULE_H
#include <stddef.h>
#include <stdint.h>
#define NUS_MB2_MODULE_NAME_MAX 127u
#define NUS_MB2_SYSTEM_SEED_NAME "nusantara-system-seed"
typedef enum {
 NUS_MB2_MODULE_OK=0,
 NUS_MB2_MODULE_INVALID=1,
 NUS_MB2_MODULE_MBI=2,
 NUS_MB2_MODULE_TAG=3,
 NUS_MB2_MODULE_RANGE=4,
 NUS_MB2_MODULE_MISSING=5,
 NUS_MB2_MODULE_DUPLICATE=6,
 NUS_MB2_MODULE_OVERLAP=7
} nus_mb2_module_result;
typedef struct {
 uint32_t physical_start;
 uint32_t physical_end;
 char command_line[NUS_MB2_MODULE_NAME_MAX+1u];
} nus_mb2_module;
/*
 * Find exactly one named Multiboot2 module in a bounded, kernel-owned copy of
 * the information block. Validates every module tag and rejects any other
 * module whose physical range overlaps the selected module. This routine
 * only reports metadata; it does not map, reserve, dereference or mount it.
 * Output is unchanged unless the complete MBI and all module ranges validate.
 */
nus_mb2_module_result nus_mb2_find_module(
 const void *multiboot_info,size_t available_bytes,
 const char *wanted_name,nus_mb2_module *out);
#endif
