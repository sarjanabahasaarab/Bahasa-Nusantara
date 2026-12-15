/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fdt-header.h"

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24); p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8); p[3] = (uint8_t)v;
}

static void make_valid(uint8_t blob[80])
{
    memset(blob, 0, 80u);
    put32(blob, UINT32_C(0xd00dfeed));
    put32(blob + 4, 80u);
    put32(blob + 8, 40u);
    put32(blob + 12, 56u);
    put32(blob + 16, 64u);
    put32(blob + 20, 17u);
    put32(blob + 24, 16u);
    put32(blob + 32, 8u);
    put32(blob + 36, 16u);
    /* Reserve map at 64 is terminated by the zero-filled record at 64. */
}

int main(void)
{
    uint8_t blob[80];
    uint32_t total = 0u;

    make_valid(blob);
    assert(nusantara_arm64_fdt_validate_header(blob, sizeof(blob), &total) ==
           NUSANTARA_ARM64_FDT_OK);
    assert(total == sizeof(blob));

    assert(nusantara_arm64_fdt_validate_header(blob, 39u, &total) ==
           NUSANTARA_ARM64_FDT_TRUNCATED);

    blob[0] = 0u;
    assert(nusantara_arm64_fdt_validate_header(blob, sizeof(blob), &total) ==
           NUSANTARA_ARM64_FDT_BAD_MAGIC);
    make_valid(blob);

    put32(blob + 20, 18u);
    assert(nusantara_arm64_fdt_validate_header(blob, sizeof(blob), &total) ==
           NUSANTARA_ARM64_FDT_BAD_VERSION);
    make_valid(blob);

    put32(blob + 8, 41u);
    assert(nusantara_arm64_fdt_validate_header(blob, sizeof(blob), &total) ==
           NUSANTARA_ARM64_FDT_INVALID_LAYOUT);
    make_valid(blob);

    put32(blob + 16, 72u);
    assert(nusantara_arm64_fdt_validate_header(blob, sizeof(blob), &total) ==
           NUSANTARA_ARM64_FDT_INVALID_LAYOUT);
    make_valid(blob);

    /* FDT structure blocks contain 32-bit tokens and must be word-sized. */
    put32(blob + 36, 14u);
    assert(nusantara_arm64_fdt_validate_header(blob, sizeof(blob), &total) ==
           NUSANTARA_ARM64_FDT_INVALID_LAYOUT);
    make_valid(blob);

    /* The strings block starts on a 4-byte boundary. */
    put32(blob + 12, 57u);
    assert(nusantara_arm64_fdt_validate_header(blob, sizeof(blob), &total) ==
           NUSANTARA_ARM64_FDT_INVALID_LAYOUT);

    assert(nusantara_arm64_fdt_validate_header(0, sizeof(blob), &total) ==
           NUSANTARA_ARM64_FDT_INVALID_ARGUMENT);
    puts("Phase 147: bounded ARM64 FDT header validation: PASS");
    return 0;
}
