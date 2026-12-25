#include "09-filesystem-namespace.h"

static int tables_valid(const nus_fs_inode_table *inodes,
                        const nus_fs_directory_table *directories) {
    return inodes != 0 && inodes->slots != 0 && inodes->capacity != 0u &&
           inodes->count <= inodes->capacity &&
           directories != 0 && directories->entries != 0 &&
           directories->capacity != 0u &&
           directories->count <= directories->capacity;
}

nus_fs_namespace_result nus_fs_namespace_create(
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    uint64_t parent_inode, const nus_fs_metadata *new_metadata,
    const char *name, size_t name_length) {
    const nus_fs_metadata *parent;
    nus_fs_inode_result inode_result;
    nus_fs_directory_result directory_result;

    if (!tables_valid(inodes, directories) || parent_inode == 0u ||
        new_metadata == 0 || name == 0 || name_length == 0u ||
        name_length > NUS_FS_NAME_MAX ||
        !nus_fs_metadata_validate(new_metadata) ||
        new_metadata->inode_number == parent_inode)
        return NUS_FS_NAMESPACE_INVALID;

    parent = nus_fs_inode_table_find(inodes, parent_inode);
    if (parent == 0) return NUS_FS_NAMESPACE_CORRUPT;
    if (parent->type != NUS_FS_NODE_DIRECTORY)
        return NUS_FS_NAMESPACE_NOT_DIRECTORY;
    if (nus_fs_inode_table_find(inodes, new_metadata->inode_number) != 0)
        return NUS_FS_NAMESPACE_EXISTS;
    if (nus_fs_directory_find(directories, parent_inode, name, name_length) != 0)
        return NUS_FS_NAMESPACE_EXISTS;
    if (inodes->count == inodes->capacity ||
        directories->count == directories->capacity)
        return NUS_FS_NAMESPACE_FULL;

    inode_result = nus_fs_inode_table_insert(inodes, new_metadata);
    if (inode_result != NUS_FS_INODE_OK)
        return inode_result == NUS_FS_INODE_FULL
            ? NUS_FS_NAMESPACE_FULL : NUS_FS_NAMESPACE_INVALID;

    directory_result = nus_fs_directory_insert(
        directories, parent_inode, new_metadata->inode_number, name, name_length);
    if (directory_result != NUS_FS_DIR_OK) {
        (void)nus_fs_inode_table_remove(inodes, new_metadata->inode_number);
        if (directory_result == NUS_FS_DIR_DUPLICATE)
            return NUS_FS_NAMESPACE_EXISTS;
        if (directory_result == NUS_FS_DIR_FULL)
            return NUS_FS_NAMESPACE_FULL;
        return NUS_FS_NAMESPACE_INVALID;
    }
    return NUS_FS_NAMESPACE_OK;
}

nus_fs_namespace_result nus_fs_namespace_unlink(
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    uint64_t parent_inode, const char *name, size_t name_length) {
    const nus_fs_metadata *parent;
    const nus_fs_directory_entry *entry;
    const nus_fs_metadata *target;
    uint64_t target_inode;
    nus_fs_node_type target_type;
    nus_fs_directory_result directory_result;

    if (!tables_valid(inodes, directories) || parent_inode == 0u ||
        name == 0 || name_length == 0u || name_length > NUS_FS_NAME_MAX)
        return NUS_FS_NAMESPACE_INVALID;

    parent = nus_fs_inode_table_find(inodes, parent_inode);
    if (parent == 0) return NUS_FS_NAMESPACE_CORRUPT;
    if (parent->type != NUS_FS_NODE_DIRECTORY)
        return NUS_FS_NAMESPACE_NOT_DIRECTORY;

    entry = nus_fs_directory_find(directories, parent_inode, name, name_length);
    if (entry == 0) return NUS_FS_NAMESPACE_NOT_FOUND;
    target_inode = entry->child_inode;
    target = nus_fs_inode_table_find(inodes, target_inode);
    if (target == 0) return NUS_FS_NAMESPACE_CORRUPT;
    if (target_inode == parent_inode) return NUS_FS_NAMESPACE_PROTECTED;
    if ((target->flags & NUS_FS_META_IMMUTABLE) != 0u)
        return NUS_FS_NAMESPACE_PROTECTED;

    target_type = target->type;
    if (target_type == NUS_FS_NODE_DIRECTORY) {
        size_t i;
        for (i = 0u; i < directories->capacity; ++i) {
            const nus_fs_directory_entry *child = &directories->entries[i];
            if (child->occupied && child->parent_inode == target_inode)
                return NUS_FS_NAMESPACE_NOT_EMPTY;
        }
    }

    directory_result = nus_fs_directory_remove(
        directories, parent_inode, name, name_length);
    if (directory_result != NUS_FS_DIR_OK)
        return directory_result == NUS_FS_DIR_NOT_FOUND
            ? NUS_FS_NAMESPACE_NOT_FOUND : NUS_FS_NAMESPACE_INVALID;

    if (nus_fs_inode_table_remove(inodes, target_inode) != NUS_FS_INODE_OK) {
        (void)nus_fs_directory_insert(
            directories, parent_inode, target_inode, name, name_length);
        return NUS_FS_NAMESPACE_CORRUPT;
    }
    return NUS_FS_NAMESPACE_OK;
}

nus_fs_namespace_result nus_fs_namespace_rename(
    nus_fs_inode_table *inodes, nus_fs_directory_table *directories,
    uint64_t parent_inode, const char *old_name, size_t old_length,
    const char *new_name, size_t new_length) {
    const nus_fs_metadata *parent;
    const nus_fs_directory_entry *entry;
    const nus_fs_metadata *target;
    nus_fs_directory_result result;

    if (!tables_valid(inodes, directories) || parent_inode == 0u ||
        old_name == 0 || new_name == 0 || old_length == 0u ||
        new_length == 0u || old_length > NUS_FS_NAME_MAX ||
        new_length > NUS_FS_NAME_MAX)
        return NUS_FS_NAMESPACE_INVALID;

    parent = nus_fs_inode_table_find(inodes, parent_inode);
    if (parent == 0) return NUS_FS_NAMESPACE_CORRUPT;
    if (parent->type != NUS_FS_NODE_DIRECTORY)
        return NUS_FS_NAMESPACE_NOT_DIRECTORY;

    entry = nus_fs_directory_find(directories, parent_inode, old_name, old_length);
    if (entry == 0) return NUS_FS_NAMESPACE_NOT_FOUND;
    target = nus_fs_inode_table_find(inodes, entry->child_inode);
    if (target == 0) return NUS_FS_NAMESPACE_CORRUPT;
    if ((target->flags & NUS_FS_META_IMMUTABLE) != 0u)
        return NUS_FS_NAMESPACE_PROTECTED;

    result = nus_fs_directory_rename(
        directories, parent_inode, old_name, old_length, new_name, new_length);
    if (result == NUS_FS_DIR_OK) return NUS_FS_NAMESPACE_OK;
    if (result == NUS_FS_DIR_DUPLICATE) return NUS_FS_NAMESPACE_EXISTS;
    if (result == NUS_FS_DIR_NOT_FOUND) return NUS_FS_NAMESPACE_NOT_FOUND;
    return NUS_FS_NAMESPACE_INVALID;
}
