/* SPDX-License-Identifier: Apache-2.0 */
#include "09-system-seed-contract.h"
#include "09-initramfs-rofs.h"
#include <stddef.h>
#include <stdint.h>
static int contains(const uint8_t *data, size_t size,
                    const char *needle, size_t needle_size) {
    if (data == 0 || needle == 0 || needle_size == 0u || needle_size > size)
        return 0;
    for (size_t i = 0u; i <= size - needle_size; ++i) {
        size_t j = 0u;
        while (j < needle_size && data[i + j] == (uint8_t)needle[j]) ++j;
        if (j == needle_size) return 1;
    }
    return 0;
}
static nus_system_seed_result require_directory(const char *path) {
    nus_initramfs_rofs_node node;
    nus_initramfs_rofs_result result = nus_initramfs_rofs_lookup(path, &node);
    if (result != NUS_INITRAMFS_ROFS_OK) return NUS_SYSTEM_SEED_MISSING_DIRECTORY;
    return node.kind == NUS_INITRAMFS_NEWC_DIRECTORY
        ? NUS_SYSTEM_SEED_OK : NUS_SYSTEM_SEED_MISSING_DIRECTORY;
}
static nus_system_seed_result require_file_marker(
    const char *path, const char *marker, size_t marker_size) {
    nus_initramfs_rofs_node node;
    nus_initramfs_rofs_result result = nus_initramfs_rofs_lookup(path, &node);
    if (result != NUS_INITRAMFS_ROFS_OK) return NUS_SYSTEM_SEED_MISSING_FILE;
    if (node.kind != NUS_INITRAMFS_NEWC_REGULAR) return NUS_SYSTEM_SEED_NOT_REGULAR;
    if (node.size > 4096u) return NUS_SYSTEM_SEED_TOO_LARGE;
    return contains(node.data, node.size, marker, marker_size)
        ? NUS_SYSTEM_SEED_OK : NUS_SYSTEM_SEED_CONTENT_INVALID;
}
nus_system_seed_result nus_system_seed_validate(void) {
    nus_system_seed_result result;
    if (!nus_initramfs_rofs_is_mounted()) return NUS_SYSTEM_SEED_INVALID;
    result = require_directory("/etc");
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_directory("/usr");
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_directory("/usr/share");
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_directory("/usr/share/nusantara");
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_file_marker("/etc/nusantara-release",
        "NAMA=NUSANTARA OS", sizeof("NAMA=NUSANTARA OS") - 1u);
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_file_marker("/etc/nusantara-release",
        "BAHASA=Indonesia", sizeof("BAHASA=Indonesia") - 1u);
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_file_marker("/etc/nusantara-release",
        "FORMAT_ROOTFS=NUSFS-v3", sizeof("FORMAT_ROOTFS=NUSFS-v3") - 1u);
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_file_marker("/etc/nusantara-release",
        "STATUS=SEED-METADATA-ONLY", sizeof("STATUS=SEED-METADATA-ONLY") - 1u);
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_file_marker("/etc/locale.conf",
        "LANG=id_ID.UTF-8", sizeof("LANG=id_ID.UTF-8") - 1u);
    if (result != NUS_SYSTEM_SEED_OK) return result;
    return require_file_marker("/usr/share/nusantara/boot-status.txt",
        "metadata seed sistem", sizeof("metadata seed sistem") - 1u);
}
