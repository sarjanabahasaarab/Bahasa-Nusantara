/* SPDX-License-Identifier: Apache-2.0 */
#include "09-initramfs-rofs.h"
#include <string.h>
typedef struct {
    nus_initramfs_rofs_node node;
} rofs_record;
static rofs_record records[NUS_INITRAMFS_ROFS_MAX_ENTRIES];
static size_t record_count;
static int mounted;
static int collect_entry(void *context, const nus_initramfs_newc_entry *entry) {
    (void)context;
    if (entry == 0 || record_count >= NUS_INITRAMFS_ROFS_MAX_ENTRIES) return -1;
    records[record_count].node.kind = entry->kind;
    records[record_count].node.archive_path = entry->path;
    records[record_count].node.path_length = entry->path_length;
    records[record_count].node.data = entry->data;
    records[record_count].node.size = entry->size;
    records[record_count].node.mode = entry->mode;
    ++record_count;
    return 0;
}
static int canonical_path(const char *path, const char **relative, size_t *length) {
    size_t n = 0u;
    if (path == 0 || relative == 0 || length == 0 || path[0] != '/') return 0;
    while (path[n] != '\0') {
        unsigned char c = (unsigned char)path[n];
        if (c < 0x20u || c >= 0x80u || c == '\\') return 0;
        if (n >= NUS_INITRAMFS_NEWC_MAX_PATH) return 0;
        ++n;
    }
    if (n == 1u) { *relative = path + 1; *length = 0u; return 1; }
    if (path[n - 1u] == '/') return 0;
    for (size_t i = 1u; i < n; ++i) {
        if (path[i] == '/' && (path[i - 1u] == '/' ||
            (i >= 2u && path[i - 2u] == '/' && path[i - 1u] == '.'))) return 0;
        if (path[i] == '.' && (i + 1u == n || path[i + 1u] == '/')) return 0;
        if (path[i] == '.' && i + 1u < n && path[i + 1u] == '.' &&
            (i + 2u == n || path[i + 2u] == '/')) return 0;
    }
    *relative = path + 1u;
    *length = n - 1u;
    return 1;
}
nus_initramfs_rofs_result nus_initramfs_rofs_mount(const void *archive, size_t archive_bytes) {
    nus_initramfs_newc_stats stats;
    nus_initramfs_newc_result result;
    mounted = 0;
    record_count = 0u;
    memset(records, 0, sizeof records);
    if (archive == 0 || archive_bytes == 0u) return NUS_INITRAMFS_ROFS_INVALID;
    result = nus_initramfs_newc_walk(archive, archive_bytes, collect_entry, 0, &stats);
    if (result != NUS_INITRAMFS_NEWC_OK) {
        record_count = 0u;
        memset(records, 0, sizeof records);
        return result == NUS_INITRAMFS_NEWC_CALLBACK
            ? NUS_INITRAMFS_ROFS_CAPACITY : NUS_INITRAMFS_ROFS_ARCHIVE;
    }
    if (stats.entries != record_count || record_count == 0u) {
        record_count = 0u;
        return NUS_INITRAMFS_ROFS_ARCHIVE;
    }
    mounted = 1;
    return NUS_INITRAMFS_ROFS_OK;
}
int nus_initramfs_rofs_is_mounted(void) { return mounted; }
size_t nus_initramfs_rofs_entry_count(void) { return mounted ? record_count : 0u; }
nus_initramfs_rofs_result nus_initramfs_rofs_lookup(
    const char *absolute_path, nus_initramfs_rofs_node *out) {
    const char *relative;
    size_t length;
    if (!mounted) return NUS_INITRAMFS_ROFS_NOT_MOUNTED;
    if (out == 0 || !canonical_path(absolute_path, &relative, &length))
        return NUS_INITRAMFS_ROFS_INVALID;
    if (length == 0u) {
        out->kind = NUS_INITRAMFS_NEWC_DIRECTORY;
        out->archive_path = "";
        out->path_length = 0u;
        out->data = 0;
        out->size = record_count;
        out->mode = 0755u;
        return NUS_INITRAMFS_ROFS_OK;
    }
    for (size_t i = 0u; i < record_count; ++i) {
        const nus_initramfs_rofs_node *node = &records[i].node;
        if (node->path_length == length &&
            memcmp(node->archive_path, relative, length) == 0) {
            *out = *node;
            return NUS_INITRAMFS_ROFS_OK;
        }
    }
    return NUS_INITRAMFS_ROFS_NOT_FOUND;
}
nus_initramfs_rofs_result nus_initramfs_rofs_read(
    const char *absolute_path, size_t offset, void *buffer,
    size_t capacity, size_t *bytes_read) {
    nus_initramfs_rofs_node node;
    nus_initramfs_rofs_result result;
    size_t amount;
    if (bytes_read == 0) return NUS_INITRAMFS_ROFS_INVALID;
    *bytes_read = 0u;
    result = nus_initramfs_rofs_lookup(absolute_path, &node);
    if (result != NUS_INITRAMFS_ROFS_OK) return result;
    if (node.kind != NUS_INITRAMFS_NEWC_REGULAR) return NUS_INITRAMFS_ROFS_NOT_REGULAR;
    if (offset > node.size) return NUS_INITRAMFS_ROFS_RANGE;
    amount = node.size - offset;
    if (amount > capacity) amount = capacity;
    if (amount != 0u && buffer == 0) return NUS_INITRAMFS_ROFS_INVALID;
    if (amount != 0u) memcpy(buffer, node.data + offset, amount);
    *bytes_read = amount;
    return NUS_INITRAMFS_ROFS_OK;
}
