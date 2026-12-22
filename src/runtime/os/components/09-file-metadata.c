#include "09-file-metadata.h"

int nus_fs_metadata_validate(const nus_fs_metadata *m) {
    if (m == 0) return 0;
    if (m->inode_number == 0u || m->link_count == 0u) return 0;
    if (m->permissions > 0777u) return 0;
    if ((m->flags & ~((uint32_t)NUS_FS_META_SUPPORTED_FLAGS)) != 0u) return 0;
    if (m->modified_ns < m->created_ns) return 0;
    switch (m->type) {
        case NUS_FS_NODE_REGULAR:
        case NUS_FS_NODE_DIRECTORY:
        case NUS_FS_NODE_SYMLINK:
            return 1;
        default:
            return 0;
    }
}
