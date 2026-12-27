/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_INITRAMFS_NATIVE_BOOT_H
#define NUSANTARA_X86_64_INITRAMFS_NATIVE_BOOT_H
#include <stddef.h>
int nusantara_kernel_native_initramfs_probe(const void *multiboot_info,
                                            size_t multiboot_info_bytes);
#endif
