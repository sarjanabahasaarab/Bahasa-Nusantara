/* SPDX-License-Identifier: Apache-2.0 */
#include "09-system-seed-contract.h"
#include "09-initramfs-rofs.h"
#include <stddef.h>
#include <stdint.h>

#define NUS_INIT_MAX_BYTES (1024u * 1024u)
#define NUS_ELF64_HEADER_BYTES 64u
#define NUS_ELF64_PROGRAM_HEADER_BYTES 56u
#define NUS_ELF64_MAX_LOAD_SEGMENTS 16u
#define NUS_USER_ADDRESS_LIMIT UINT64_C(0x0000800000000000)

static uint16_t read16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}
static uint32_t read32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t read64(const uint8_t *p) {
    return (uint64_t)read32(p) | ((uint64_t)read32(p + 4u) << 32);
}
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

/* Validate a static, little-endian ELF64 x86_64 executable without allocating.
 * Dynamic/interpreter-based executables are intentionally not accepted yet. */
static int validate_init_elf(void) {
    nus_initramfs_rofs_node node;
    const uint8_t *data;
    uint64_t entry, phoff;
    uint16_t phentsize, phnum;
    uint32_t load_count = 0u;
    int entry_executable = 0;
    if (nus_initramfs_rofs_lookup("/init", &node) != NUS_INITRAMFS_ROFS_OK ||
        node.kind != NUS_INITRAMFS_NEWC_REGULAR ||
        (node.mode & 0111u) == 0u || node.data == 0 ||
        node.size < NUS_ELF64_HEADER_BYTES || node.size > NUS_INIT_MAX_BYTES)
        return 0;
    data = node.data;
    if (data[0] != 0x7fu || data[1] != 'E' || data[2] != 'L' || data[3] != 'F' ||
        data[4] != 2u || data[5] != 1u || data[6] != 1u ||
        read16(data + 16u) != 2u || read16(data + 18u) != 62u ||
        read32(data + 20u) != 1u || read16(data + 52u) != NUS_ELF64_HEADER_BYTES)
        return 0;
    entry = read64(data + 24u);
    phoff = read64(data + 32u);
    phentsize = read16(data + 54u);
    phnum = read16(data + 56u);
    if (entry < 0x1000u || entry >= NUS_USER_ADDRESS_LIMIT ||
        phentsize != NUS_ELF64_PROGRAM_HEADER_BYTES ||
        phnum == 0u || phnum > NUS_ELF64_MAX_LOAD_SEGMENTS ||
        phoff > node.size ||
        (uint64_t)phnum * phentsize > (uint64_t)node.size - phoff)
        return 0;
    for (uint16_t i = 0u; i < phnum; ++i) {
        const uint8_t *ph = data + (size_t)phoff +
            (size_t)i * NUS_ELF64_PROGRAM_HEADER_BYTES;
        uint32_t type = read32(ph);
        uint32_t flags = read32(ph + 4u);
        uint64_t offset = read64(ph + 8u);
        uint64_t vaddr = read64(ph + 16u);
        uint64_t filesz = read64(ph + 32u);
        uint64_t memsz = read64(ph + 40u);
        if (type == 3u || type == 2u) return 0; /* PT_INTERP / PT_DYNAMIC */
        if (type != 1u) continue; /* PT_LOAD */
        if (filesz > memsz || offset > node.size ||
            filesz > (uint64_t)node.size - offset ||
            vaddr < 0x1000u || vaddr >= NUS_USER_ADDRESS_LIMIT ||
            memsz > NUS_USER_ADDRESS_LIMIT - vaddr)
            return 0;
        ++load_count;
        if ((flags & 1u) != 0u && entry >= vaddr && entry - vaddr < memsz)
            entry_executable = 1;
    }
    return load_count != 0u && entry_executable;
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
        "STATUS=INIT-ELF-PREPARED-NOT-LAUNCHED",
        sizeof("STATUS=INIT-ELF-PREPARED-NOT-LAUNCHED") - 1u);
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_file_marker("/etc/locale.conf",
        "LANG=id_ID.UTF-8", sizeof("LANG=id_ID.UTF-8") - 1u);
    if (result != NUS_SYSTEM_SEED_OK) return result;
    result = require_file_marker("/usr/share/nusantara/boot-status.txt",
        "native init ELF64 disiapkan", sizeof("native init ELF64 disiapkan") - 1u);
    if (result != NUS_SYSTEM_SEED_OK) return result;
    return validate_init_elf() ? NUS_SYSTEM_SEED_OK : NUS_SYSTEM_SEED_INIT_INVALID;
}
