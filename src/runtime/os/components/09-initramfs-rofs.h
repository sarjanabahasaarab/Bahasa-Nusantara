/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_COMPONENT_09_INITRAMFS_ROFS_H
#define NUSANTARA_COMPONENT_09_INITRAMFS_ROFS_H
#include <stddef.h>
#include <stdint.h>
#include "09-initramfs-newc.h"
#define NUS_INITRAMFS_ROFS_MAX_ENTRIES 256u
typedef enum {
    NUS_INITRAMFS_ROFS_OK = 0,
    NUS_INITRAMFS_ROFS_INVALID = 1,
    NUS_INITRAMFS_ROFS_NOT_MOUNTED = 2,
    NUS_INITRAMFS_ROFS_NOT_FOUND = 3,
    NUS_INITRAMFS_ROFS_NOT_REGULAR = 4,
    NUS_INITRAMFS_ROFS_RANGE = 5,
    NUS_INITRAMFS_ROFS_CAPACITY = 6,
    NUS_INITRAMFS_ROFS_ARCHIVE = 7
} nus_initramfs_rofs_result;
typedef struct {
    nus_initramfs_newc_kind kind;
    const char *archive_path;
    size_t path_length;
    const uint8_t *data;
    size_t size;
    uint32_t mode;
} nus_initramfs_rofs_node;
/* A directory entry is borrowed from the mounted archive. */
typedef struct {
    nus_initramfs_rofs_node node;
} nus_initramfs_rofs_dirent;
/* Single-CPU bootstrap API. Mount once before SMP/user processes are started.
 * The archive must remain reserved and mapped for the lifetime of this view. */
nus_initramfs_rofs_result nus_initramfs_rofs_mount(
    const void *archive, size_t archive_bytes);
int nus_initramfs_rofs_is_mounted(void);
size_t nus_initramfs_rofs_entry_count(void);
/* Paths are absolute, canonical UTF-8/ASCII paths; traversal is rejected. */
nus_initramfs_rofs_result nus_initramfs_rofs_lookup(
    const char *absolute_path, nus_initramfs_rofs_node *out);
/* Enumerate direct children only. `count_out` receives the total number of
 * children; when capacity is too small, the call returns CAPACITY and writes
 * the first `capacity` entries. Borrowed archive pointers remain valid while mounted. */
nus_initramfs_rofs_result nus_initramfs_rofs_readdir(
    const char *absolute_path, nus_initramfs_rofs_dirent *entries,
    size_t capacity, size_t *count_out);
nus_initramfs_rofs_result nus_initramfs_rofs_read(
    const char *absolute_path, size_t offset, void *buffer,
    size_t capacity, size_t *bytes_read);
#endif
