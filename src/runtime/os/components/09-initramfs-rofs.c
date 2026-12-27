/* SPDX-License-Identifier: Apache-2.0 */
#include "09-initramfs-rofs.h"
#include <string.h>
typedef struct {
    const uint8_t *archive;
    size_t archive_bytes;
    size_t entries;
    int mounted;
} rofs_state;
/* Nonzero initial fields keep this small state in the loadable .data segment.
 * The native payload builder currently serializes .text/.rodata/.data only. */
static rofs_state state = { 0, 0u, 1u, 0 };
typedef struct {
    size_t entries;
    size_t directory_count;
    const char *directory_paths[NUS_INITRAMFS_ROFS_MAX_ENTRIES];
    size_t directory_lengths[NUS_INITRAMFS_ROFS_MAX_ENTRIES];
    int overflow;
} mount_context;
typedef struct {
    const char *path;
    size_t path_length;
    nus_initramfs_rofs_node *out;
    int found;
} lookup_context;
/* The archive parser guarantees folded lexical ordering. Therefore every
 * explicit parent directory must already have appeared when its child is
 * visited. Root is implicit and needs no archive record. */
static int validate_hierarchy(void *opaque, const nus_initramfs_newc_entry *entry) {
    mount_context *context = (mount_context *)opaque;
    if (context == 0 || entry == 0) return -1;
    if (context->entries >= NUS_INITRAMFS_ROFS_MAX_ENTRIES) {
        context->overflow = 1;
        return -1;
    }
    for (size_t i = 0u; i < entry->path_length; ++i) {
        if (entry->path[i] == '/') {
            int parent_found = 0;
            for (size_t j = 0u; j < context->directory_count; ++j) {
                if (context->directory_lengths[j] == i &&
                    memcmp(context->directory_paths[j], entry->path, i) == 0) {
                    parent_found = 1;
                    break;
                }
            }
            if (!parent_found) return -1;
        }
    }
    if (entry->kind == NUS_INITRAMFS_NEWC_DIRECTORY) {
        if (context->directory_count >= NUS_INITRAMFS_ROFS_MAX_ENTRIES) {
            context->overflow = 1;
            return -1;
        }
        context->directory_paths[context->directory_count] = entry->path;
        context->directory_lengths[context->directory_count] = entry->path_length;
        ++context->directory_count;
    }
    ++context->entries;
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
    if (n == 1u) { *relative = path + 1u; *length = 0u; return 1; }
    if (path[n - 1u] == '/') return 0;
    for (size_t i = 1u; i < n; ++i) {
        if (path[i] == '/' && path[i - 1u] == '/') return 0;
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
    mount_context context = { 0u, 0u, { 0 }, { 0u }, 0 };
    nus_initramfs_newc_result result;
    state.mounted = 0;
    state.archive = 0;
    state.archive_bytes = 0u;
    state.entries = 0u;
    if (archive == 0 || archive_bytes == 0u) return NUS_INITRAMFS_ROFS_INVALID;
    result = nus_initramfs_newc_walk(archive, archive_bytes, validate_hierarchy, &context, &stats);
    if (result != NUS_INITRAMFS_NEWC_OK)
        return result == NUS_INITRAMFS_NEWC_CALLBACK && context.overflow
            ? NUS_INITRAMFS_ROFS_CAPACITY : NUS_INITRAMFS_ROFS_ARCHIVE;
    if (stats.entries == 0u || stats.entries != context.entries)
        return NUS_INITRAMFS_ROFS_ARCHIVE;
    state.archive = (const uint8_t *)archive;
    state.archive_bytes = archive_bytes;
    state.entries = stats.entries;
    state.mounted = 1;
    return NUS_INITRAMFS_ROFS_OK;
}
int nus_initramfs_rofs_is_mounted(void) { return state.mounted; }
size_t nus_initramfs_rofs_entry_count(void) { return state.mounted ? state.entries : 0u; }
static int find_entry(void *opaque, const nus_initramfs_newc_entry *entry) {
    lookup_context *context = (lookup_context *)opaque;
    if (context == 0 || entry == 0) return -1;
    if (entry->path_length == context->path_length &&
        memcmp(entry->path, context->path, context->path_length) == 0) {
        context->out->kind = entry->kind;
        context->out->archive_path = entry->path;
        context->out->path_length = entry->path_length;
        context->out->data = entry->data;
        context->out->size = entry->size;
        context->out->mode = entry->mode;
        context->found = 1;
    }
    return 0;
}
nus_initramfs_rofs_result nus_initramfs_rofs_lookup(
    const char *absolute_path, nus_initramfs_rofs_node *out) {
    const char *relative;
    size_t length;
    if (!state.mounted) return NUS_INITRAMFS_ROFS_NOT_MOUNTED;
    if (out == 0 || !canonical_path(absolute_path, &relative, &length))
        return NUS_INITRAMFS_ROFS_INVALID;
    if (length == 0u) {
        out->kind = NUS_INITRAMFS_NEWC_DIRECTORY;
        out->archive_path = "";
        out->path_length = 0u;
        out->data = 0;
        out->size = state.entries;
        out->mode = 0755u;
        return NUS_INITRAMFS_ROFS_OK;
    }
    lookup_context context = { relative, length, out, 0 };
    nus_initramfs_newc_stats stats;
    if (nus_initramfs_newc_walk(state.archive, state.archive_bytes,
            find_entry, &context, &stats) != NUS_INITRAMFS_NEWC_OK)
        return NUS_INITRAMFS_ROFS_ARCHIVE;
    return context.found ? NUS_INITRAMFS_ROFS_OK : NUS_INITRAMFS_ROFS_NOT_FOUND;
}

typedef struct {
    const char *prefix;
    size_t prefix_length;
    nus_initramfs_rofs_dirent *entries;
    size_t capacity;
    size_t count;
} readdir_context;
static int collect_child(void *opaque, const nus_initramfs_newc_entry *entry) {
    readdir_context *context = (readdir_context *)opaque;
    if (context == 0 || entry == 0) return -1;
    const char *child = entry->path;
    size_t child_length = entry->path_length;
    if (context->prefix_length != 0u) {
        if (entry->path_length <= context->prefix_length ||
            memcmp(entry->path, context->prefix, context->prefix_length) != 0 ||
            entry->path[context->prefix_length] != '/') return 0;
        child = entry->path + context->prefix_length + 1u;
        child_length = entry->path_length - context->prefix_length - 1u;
    }
    if (memchr(child, '/', child_length) != 0) return 0;
    if (context->count < context->capacity) {
        nus_initramfs_rofs_node *node = &context->entries[context->count].node;
        node->kind = entry->kind;
        node->archive_path = entry->path;
        node->path_length = entry->path_length;
        node->data = entry->data;
        node->size = entry->size;
        node->mode = entry->mode;
    }
    ++context->count;
    return 0;
}
nus_initramfs_rofs_result nus_initramfs_rofs_readdir(
    const char *absolute_path, nus_initramfs_rofs_dirent *entries,
    size_t capacity, size_t *count_out) {
    const char *relative;
    size_t length;
    nus_initramfs_rofs_node directory;
    nus_initramfs_rofs_result result;
    nus_initramfs_newc_stats stats;
    if (count_out == 0 || (capacity != 0u && entries == 0))
        return NUS_INITRAMFS_ROFS_INVALID;
    *count_out = 0u;
    if (!state.mounted) return NUS_INITRAMFS_ROFS_NOT_MOUNTED;
    if (!canonical_path(absolute_path, &relative, &length))
        return NUS_INITRAMFS_ROFS_INVALID;
    result = nus_initramfs_rofs_lookup(absolute_path, &directory);
    if (result != NUS_INITRAMFS_ROFS_OK) return result;
    if (directory.kind != NUS_INITRAMFS_NEWC_DIRECTORY)
        return NUS_INITRAMFS_ROFS_NOT_REGULAR;
    readdir_context context = { relative, length, entries, capacity, 0u };
    if (nus_initramfs_newc_walk(state.archive, state.archive_bytes,
            collect_child, &context, &stats) != NUS_INITRAMFS_NEWC_OK)
        return NUS_INITRAMFS_ROFS_ARCHIVE;
    *count_out = context.count;
    return context.count > capacity ? NUS_INITRAMFS_ROFS_CAPACITY : NUS_INITRAMFS_ROFS_OK;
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
