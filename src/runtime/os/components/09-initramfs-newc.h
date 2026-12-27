#ifndef NUSANTARA_COMPONENT_09_INITRAMFS_NEWC_H
#define NUSANTARA_COMPONENT_09_INITRAMFS_NEWC_H
#include <stddef.h>
#include <stdint.h>
#define NUS_INITRAMFS_NEWC_MAX_ENTRIES 100000u
#define NUS_INITRAMFS_NEWC_MAX_PATH 4096u
#define NUS_INITRAMFS_NEWC_MAX_COMPONENT 63u
typedef enum {
 NUS_INITRAMFS_NEWC_OK=0,
 NUS_INITRAMFS_NEWC_INVALID=1,
 NUS_INITRAMFS_NEWC_TRUNCATED=2,
 NUS_INITRAMFS_NEWC_HEADER=3,
 NUS_INITRAMFS_NEWC_PATH=4,
 NUS_INITRAMFS_NEWC_TYPE=5,
 NUS_INITRAMFS_NEWC_ORDER=6,
 NUS_INITRAMFS_NEWC_LIMIT=7,
 NUS_INITRAMFS_NEWC_CALLBACK=8,
 NUS_INITRAMFS_NEWC_TRAILER=9
} nus_initramfs_newc_result;
typedef enum {
 NUS_INITRAMFS_NEWC_DIRECTORY=1,
 NUS_INITRAMFS_NEWC_REGULAR=2
} nus_initramfs_newc_kind;
typedef struct {
 const char *path;
 size_t path_length;
 nus_initramfs_newc_kind kind;
 uint32_t mode;
 uint32_t uid;
 uint32_t gid;
 uint32_t mtime;
 const uint8_t *data;
 size_t size;
} nus_initramfs_newc_entry;
typedef int (*nus_initramfs_newc_visit_fn)(
 void *context,const nus_initramfs_newc_entry *entry);
typedef struct {
 size_t entries;
 size_t directories;
 size_t regular_files;
 uint64_t file_bytes;
 size_t archive_bytes_consumed;
} nus_initramfs_newc_stats;
/*
 * Walk a bounded SVR4 "newc" (070701) archive without allocating or copying.
 * Only regular files and directories with normalized 0644/0755 permissions
 * are accepted. Symlinks, devices, hard-linked files, unsafe paths, duplicate
 * or case-fold-colliding names, unsorted entries and nonzero check fields fail.
 * Entry pointers are borrowed from archive and valid only during the callback.
 * Outputs are published only after a valid TRAILER!!! and zero padding.
 */
nus_initramfs_newc_result nus_initramfs_newc_walk(
 const void *archive,size_t archive_bytes,
 nus_initramfs_newc_visit_fn visit,void *context,
 nus_initramfs_newc_stats *stats_out);
#endif
