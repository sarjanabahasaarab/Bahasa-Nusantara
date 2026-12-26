#ifndef NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_V2_H
#define NUSANTARA_COMPONENT_09_DIRECTORY_RECORD_V2_H
#include "09-directory-record.h"
#include "09-inode-v2-table-io.h"
/*
 * Decode the existing 88-byte directory-record wire format against inode-v2.
 * candidate_entries must be caller-owned, disjoint from directories->entries,
 * and at least directories->capacity elements long. Live output is published
 * only after every record and inode reference validates.
 */
nus_fs_directory_record_result nus_fs_directory_record_v2_encode(
    const nus_fs_inode_v2_table *inodes,
    const nus_fs_directory_table *directories,
    uint8_t *bytes, size_t length);
nus_fs_directory_record_result nus_fs_directory_record_v2_load(
    const uint8_t *bytes, size_t length,
    const nus_fs_inode_v2_table *inodes,
    nus_fs_directory_table *directories,
    nus_fs_directory_entry *candidate_entries,
    size_t candidate_capacity);
#endif
