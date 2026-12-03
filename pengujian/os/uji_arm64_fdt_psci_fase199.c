/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fdt-psci.h"

#define STRUCT_OFF 56u
#define STRINGS_OFF 512u
#define TOTAL_SIZE 768u
static const char strings[] = "compatible\0method\0status\0";
static uint8_t blob[TOTAL_SIZE];
static uint32_t pos;
static void w32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)(v>>24); p[1]=(uint8_t)(v>>16);
    p[2]=(uint8_t)(v>>8); p[3]=(uint8_t)v;
}
static uint32_t nameoff(const char *name) {
    const char *p = strings;
    while (p < strings + sizeof(strings)) {
        if (strcmp(p, name) == 0) return (uint32_t)(p - strings);
        p += strlen(p) + 1u;
    }
    assert(0); return 0u;
}
static void token(uint32_t v) { w32(blob + pos, v); pos += 4u; }
static void node(const char *name) {
    size_t n = strlen(name) + 1u;
    token(1u); memcpy(blob + pos, name, n);
    pos = (pos + (uint32_t)n + 3u) & ~3u;
}
static void end_node(void) { token(2u); }
static void prop(const char *name, const char *value) {
    uint32_t n = (uint32_t)strlen(value) + 1u;
    uint32_t padded = (n + 3u) & ~3u;
    token(3u); w32(blob + pos, n); w32(blob + pos + 4u, nameoff(name));
    pos += 8u; memcpy(blob + pos, value, n);
    memset(blob + pos + n, 0, padded - n); pos += padded;
}
static void make_fdt(const char *compatible, const char *method,
                     const char *status, int include_psci, int duplicate_method) {
    memset(blob, 0, sizeof(blob)); pos = STRUCT_OFF;
    node("");
    if (include_psci) {
        node("psci");
        if (compatible != 0) prop("compatible", compatible);
        if (method != 0) prop("method", method);
        if (duplicate_method) prop("method", method);
        if (status != 0) prop("status", status);
        end_node();
    }
    end_node(); token(9u);
    w32(blob, UINT32_C(0xd00dfeed)); w32(blob + 4, TOTAL_SIZE);
    w32(blob + 8, STRUCT_OFF); w32(blob + 12, STRINGS_OFF);
    w32(blob + 16, 40u); w32(blob + 20, 17u); w32(blob + 24, 16u);
    w32(blob + 32, sizeof(strings)); w32(blob + 36, pos - STRUCT_OFF);
    memcpy(blob + STRINGS_OFF, strings, sizeof(strings));
}
int main(void) {
    nusantara_arm64_psci_conduit_t conduit = (nusantara_arm64_psci_conduit_t)0;
    make_fdt("arm,psci-1.0", "hvc", 0, 1, 0);
    assert(nusantara_arm64_fdt_get_psci_conduit(blob, sizeof(blob), &conduit) ==
           NUSANTARA_ARM64_FDT_PSCI_OK);
    assert(conduit == NUSANTARA_ARM64_PSCI_CONDUIT_HVC);

    make_fdt("arm,psci-0.2", "smc", "okay", 1, 0);
    assert(nusantara_arm64_fdt_get_psci_conduit(blob, sizeof(blob), &conduit) ==
           NUSANTARA_ARM64_FDT_PSCI_OK);
    assert(conduit == NUSANTARA_ARM64_PSCI_CONDUIT_SMC);

    make_fdt("vendor,unknown", "hvc", 0, 1, 0);
    assert(nusantara_arm64_fdt_get_psci_conduit(blob, sizeof(blob), &conduit) ==
           NUSANTARA_ARM64_FDT_PSCI_UNSUPPORTED);

    make_fdt("arm,psci-1.0", "invalid", 0, 1, 0);
    assert(nusantara_arm64_fdt_get_psci_conduit(blob, sizeof(blob), &conduit) ==
           NUSANTARA_ARM64_FDT_PSCI_UNSUPPORTED);

    make_fdt("arm,psci-1.0", "hvc", "disabled", 1, 0);
    assert(nusantara_arm64_fdt_get_psci_conduit(blob, sizeof(blob), &conduit) ==
           NUSANTARA_ARM64_FDT_PSCI_NOT_FOUND);

    make_fdt("arm,psci-1.0", "hvc", 0, 1, 1);
    assert(nusantara_arm64_fdt_get_psci_conduit(blob, sizeof(blob), &conduit) ==
           NUSANTARA_ARM64_FDT_PSCI_INVALID_NODE);

    make_fdt(0, 0, 0, 0, 0);
    assert(nusantara_arm64_fdt_get_psci_conduit(blob, sizeof(blob), &conduit) ==
           NUSANTARA_ARM64_FDT_PSCI_NOT_FOUND);

    assert(nusantara_arm64_fdt_get_psci_conduit(0, sizeof(blob), &conduit) ==
           NUSANTARA_ARM64_FDT_PSCI_INVALID_ARGUMENT);
    puts("Phase 199: ARM64 FDT PSCI conduit discovery: PASS");
    return 0;
}
