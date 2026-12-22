#ifndef NUSANTARA_COMPONENT_09_FILE_METADATA_H
#define NUSANTARA_COMPONENT_09_FILE_METADATA_H
#include <stdint.h>

typedef enum {
    NUS_FS_NODE_REGULAR = 1,
    NUS_FS_NODE_DIRECTORY = 2,
    NUS_FS_NODE_SYMLINK = 3
} nus_fs_node_type;

enum {
    NUS_FS_META_IMMUTABLE = 1u << 0,
    NUS_FS_META_APPEND_ONLY = 1u << 1,
    NUS_FS_META_SUPPORTED_FLAGS = NUS_FS_META_IMMUTABLE | NUS_FS_META_APPEND_ONLY
};

typedef struct {
    uint64_t inode_number;
    uint64_t size_bytes;
    uint64_t created_ns;
    uint64_t modified_ns;
    uint32_t owner_id;
    uint32_t group_id;
    uint32_t permissions;
    uint32_t link_count;
    uint32_t flags;
    nus_fs_node_type type;
} nus_fs_metadata;

/* Validate metadata fields only; this does not read or persist an inode. */
int nus_fs_metadata_validate(const nus_fs_metadata *metadata);

#endif
