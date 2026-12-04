/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_DESKTOP_COMPOSITOR_HOST_ABI_V1_H
#define NUSANTARA_ARM64_DESKTOP_COMPOSITOR_HOST_ABI_V1_H
#include <stddef.h>
#include <stdint.h>
#if defined(_WIN32)
#define NUSANTARA_HOST_ABI_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define NUSANTARA_HOST_ABI_EXPORT __attribute__((visibility("default")))
#else
#define NUSANTARA_HOST_ABI_EXPORT
#endif
#define NUSANTARA_ARM64_DESKTOP_HOST_ABI_VERSION 1u
#define NUSANTARA_ARM64_DESKTOP_HOST_MAX_COMMANDS 4096u
typedef enum nusantara_arm64_desktop_host_status {
 NUSANTARA_ARM64_DESKTOP_HOST_OK=0, NUSANTARA_ARM64_DESKTOP_HOST_INVALID_ARGUMENT=1,
 NUSANTARA_ARM64_DESKTOP_HOST_INVALID_SURFACE=2, NUSANTARA_ARM64_DESKTOP_HOST_INVALID_FORMAT=3,
 NUSANTARA_ARM64_DESKTOP_HOST_BUFFER_TOO_SMALL=4, NUSANTARA_ARM64_DESKTOP_HOST_WIRE_ERROR=5,
 NUSANTARA_ARM64_DESKTOP_HOST_SURFACE_ERROR=6
} nusantara_arm64_desktop_host_status_t;
/* Synchronous borrowed buffers; pointers are never retained. Pixel formats are FDT enum values 1..4. */
NUSANTARA_HOST_ABI_EXPORT uint32_t nusantara_arm64_desktop_host_abi_version_v1(void);
NUSANTARA_HOST_ABI_EXPORT nusantara_arm64_desktop_host_status_t
nusantara_arm64_desktop_host_execute_v1(uint8_t *pixels, uint64_t pixel_buffer_length,
 uint32_t width, uint32_t height, uint32_t stride_bytes, uint32_t pixel_format,
 const uint8_t *wire_bytes, size_t wire_length, size_t command_count,
 size_t *commands_processed, size_t *pixels_written);
#endif
