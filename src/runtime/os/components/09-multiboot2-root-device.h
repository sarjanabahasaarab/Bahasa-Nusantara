#ifndef NUSANTARA_COMPONENT_09_MULTIBOOT2_ROOT_DEVICE_H
#define NUSANTARA_COMPONENT_09_MULTIBOOT2_ROOT_DEVICE_H
#include <stddef.h>
#include <stdint.h>
#define NUS_MB2_ROOT_PARTUUID_LENGTH 36u
typedef enum {
 NUS_MB2_ROOT_NONE=0,
 NUS_MB2_ROOT_PARTUUID=1
} nus_mb2_root_kind;
typedef struct {
 nus_mb2_root_kind kind;
 char partuuid[NUS_MB2_ROOT_PARTUUID_LENGTH+1u];
} nus_mb2_root_device;
typedef enum {
 NUS_MB2_ROOT_OK=0,
 NUS_MB2_ROOT_INVALID=1,
 NUS_MB2_ROOT_MBI=2,
 NUS_MB2_ROOT_TAG=3,
 NUS_MB2_ROOT_CMDLINE=4,
 NUS_MB2_ROOT_DUPLICATE=5,
 NUS_MB2_ROOT_UNSUPPORTED=6
} nus_mb2_root_result;
/*
 * Parse the Multiboot2 information block and extract one optional
 * root=PARTUUID=<canonical UUID> argument from its command-line tag.
 * Input is a bounded, already-copied MBI byte buffer, not an untrusted
 * physical address. Output is published only on success.
 */
nus_mb2_root_result nus_mb2_parse_root_device(
 const void *multiboot_info,size_t available_bytes,nus_mb2_root_device *out);
#endif
