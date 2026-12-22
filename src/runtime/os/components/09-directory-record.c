#include "09-directory-record.h"
#include <string.h>

static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8);
}
static void put64(uint8_t *p, uint64_t v) {
    for (unsigned i = 0; i < 8u; ++i) p[i] = (uint8_t)(v >> (i * 8u));
}
static uint16_t get16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static uint64_t get64(const uint8_t *p) {
    uint64_t v = 0u;
    for (unsigned i = 0; i < 8u; ++i) v |= (uint64_t)p[i] << (i * 8u);
    return v;
}
static int valid_name(const char *name, size_t n) {
    if (name == 0 || n == 0u || n > NUS_FS_NAME_MAX) return 0;
    if ((n == 1u && name[0] == '.') ||
        (n == 2u && name[0] == '.' && name[1] == '.')) return 0;
    for (size_t i = 0; i < n; ++i) {
        unsigned char c = (unsigned char)name[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-'))
            return 0;
    }
    return 1;
}
nus_fs_directory_record_result nus_fs_directory_record_encode(
    uint64_t parent, uint64_t child, const char *name, size_t n,
    uint8_t *bytes, size_t capacity) {
    if (bytes == 0 || capacity < NUS_FS_DIRECTORY_RECORD_BYTES ||
        parent == 0u || child == 0u || !valid_name(name, n))
        return NUS_FS_DIR_RECORD_INVALID;
    memset(bytes, 0, NUS_FS_DIRECTORY_RECORD_BYTES);
    put64(bytes, parent);
    put64(bytes + 8u, child);
    put16(bytes + 16u, (uint16_t)n);
    memcpy(bytes + 24u, name, n);
    return NUS_FS_DIR_RECORD_OK;
}
nus_fs_directory_record_result nus_fs_directory_record_load(
    const uint8_t *bytes, size_t length,
    const nus_fs_inode_table *inodes,
    nus_fs_directory_table *directories) {
    if (bytes == 0 || inodes == 0 || directories == 0 ||
        inodes->slots == 0 || directories->entries == 0 ||
        length % NUS_FS_DIRECTORY_RECORD_BYTES != 0u)
        return NUS_FS_DIR_RECORD_INVALID;
    nus_fs_directory_table_init(directories, directories->entries,
                                directories->capacity);
    for (size_t off = 0u; off < length; off += NUS_FS_DIRECTORY_RECORD_BYTES) {
        const uint8_t *r = bytes + off;
        int zero = 1;
        for (size_t j = 0u; j < NUS_FS_DIRECTORY_RECORD_BYTES; ++j)
            if (r[j] != 0u) { zero = 0; break; }
        if (zero) continue;
        uint64_t parent = get64(r), child = get64(r + 8u);
        size_t n = get16(r + 16u);
        if (parent == 0u || child == 0u || n == 0u ||
            n > NUS_FS_NAME_MAX || get16(r + 18u) != 0u ||
            r[20] != 0u || r[21] != 0u || r[22] != 0u || r[23] != 0u)
            goto corrupt;
        for (size_t j = n; j < 64u; ++j)
            if (r[24u + j] != 0u) goto corrupt;
        for (size_t j = 0u; j < n; ++j)
            if (!valid_name((const char *)(r + 24u), n)) goto corrupt;
        const nus_fs_metadata *pm = nus_fs_inode_table_find(inodes, parent);
        const nus_fs_metadata *cm = nus_fs_inode_table_find(inodes, child);
        if (pm == 0 || cm == 0) goto missing;
        if (pm->type != NUS_FS_NODE_DIRECTORY) goto parent_type;
        nus_fs_directory_result ir = nus_fs_directory_insert(
            directories, parent, child, (const char *)(r + 24u), n);
        if (ir == NUS_FS_DIR_DUPLICATE) goto duplicate;
        if (ir != NUS_FS_DIR_OK) goto full;
    }
    return NUS_FS_DIR_RECORD_OK;
corrupt:
    nus_fs_directory_table_init(directories, directories->entries, directories->capacity);
    return NUS_FS_DIR_RECORD_CORRUPT;
missing:
    nus_fs_directory_table_init(directories, directories->entries, directories->capacity);
    return NUS_FS_DIR_RECORD_INODE_MISSING;
parent_type:
    nus_fs_directory_table_init(directories, directories->entries, directories->capacity);
    return NUS_FS_DIR_RECORD_PARENT_NOT_DIRECTORY;
duplicate:
    nus_fs_directory_table_init(directories, directories->entries, directories->capacity);
    return NUS_FS_DIR_RECORD_DUPLICATE;
full:
    nus_fs_directory_table_init(directories, directories->entries, directories->capacity);
    return NUS_FS_DIR_RECORD_TABLE_FULL;
}
