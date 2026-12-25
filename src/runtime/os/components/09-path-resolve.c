#include "09-path-resolve.h"
#include "09-filesystem-path.h"

nus_fs_resolve_result nus_fs_resolve_path(
    const char *path, size_t path_length, size_t maximum_path_length,
    uint64_t root_inode, const nus_fs_inode_table *inodes,
    const nus_fs_directory_table *directories, uint64_t *resolved_inode) {
    const nus_fs_metadata *current;
    uint64_t current_inode;
    size_t component_index = 0u;
    size_t offset = 0u;
    size_t length = 0u;
    int component_result;
    int require_directory;

    if (path == 0 || inodes == 0 || directories == 0 ||
        resolved_inode == 0 || root_inode == 0u ||
        inodes->slots == 0 || inodes->capacity == 0u ||
        inodes->count > inodes->capacity ||
        directories->entries == 0 || directories->capacity == 0u ||
        directories->count > directories->capacity)
        return NUS_FS_RESOLVE_INVALID;

    if (nus_fs_path_validate(path, path_length, maximum_path_length) != NUS_PATH_OK)
        return NUS_FS_RESOLVE_INVALID;

    current = nus_fs_inode_table_find(inodes, root_inode);
    if (current == 0) return NUS_FS_RESOLVE_CORRUPT;
    if (current->type != NUS_FS_NODE_DIRECTORY)
        return NUS_FS_RESOLVE_NOT_DIRECTORY;

    current_inode = root_inode;
    require_directory = path_length > 1u && path[path_length - 1u] == '/';

    for (;;) {
        const nus_fs_directory_entry *entry;
        const nus_fs_metadata *child;

        component_result = nus_fs_path_component_at(
            path, path_length, maximum_path_length, component_index,
            &offset, &length);
        if (component_result < 0) return NUS_FS_RESOLVE_INVALID;
        if (component_result == 0) break;
        if (length == 0u || length > NUS_FS_NAME_MAX)
            return NUS_FS_RESOLVE_INVALID;

        current = nus_fs_inode_table_find(inodes, current_inode);
        if (current == 0) return NUS_FS_RESOLVE_CORRUPT;
        if (current->type != NUS_FS_NODE_DIRECTORY)
            return NUS_FS_RESOLVE_NOT_DIRECTORY;

        entry = nus_fs_directory_find(directories, current_inode,
                                      path + offset, length);
        if (entry == 0) return NUS_FS_RESOLVE_NOT_FOUND;
        child = nus_fs_inode_table_find(inodes, entry->child_inode);
        if (child == 0) return NUS_FS_RESOLVE_CORRUPT;

        current_inode = entry->child_inode;
        ++component_index;
    }

    current = nus_fs_inode_table_find(inodes, current_inode);
    if (current == 0) return NUS_FS_RESOLVE_CORRUPT;
    if (require_directory && current->type != NUS_FS_NODE_DIRECTORY)
        return NUS_FS_RESOLVE_NOT_DIRECTORY;

    *resolved_inode = current_inode;
    return NUS_FS_RESOLVE_OK;
}
