/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "fdt-cpus.h"

#define STRUCT_OFF 56u
#define STRINGS_OFF 512u
#define TOTAL_SIZE 768u
static const char strings[] =
    "#address-cells\0device_type\0reg\0status\0enable-method\0";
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
static void token(uint32_t value) { w32(blob + pos, value); pos += 4u; }
static void node(const char *name) {
    size_t n = strlen(name) + 1u;
    token(1u); memcpy(blob + pos, name, n);
    pos = (pos + (uint32_t)n + 3u) & ~3u;
}
static void end_node(void) { token(2u); }
static void prop(const char *name, const void *value, uint32_t length) {
    uint32_t padded = (length + 3u) & ~3u;
    token(3u); w32(blob + pos, length); w32(blob + pos + 4u, nameoff(name));
    pos += 8u;
    if (length != 0u) memcpy(blob + pos, value, length);
    memset(blob + pos + length, 0, padded - length);
    pos += padded;
}
static void prop32(const char *name, uint32_t value) {
    uint8_t v[4]; w32(v, value); prop(name, v, sizeof(v));
}
static void prop64(const char *name, uint64_t value) {
    uint8_t v[8]; w32(v, (uint32_t)(value >> 32)); w32(v + 4, (uint32_t)value);
    prop(name, v, sizeof(v));
}
static void make_fdt(uint64_t second_mpidr, uint32_t second_reg_length) {
    static const char cpu[] = "cpu";
    static const char okay[] = "okay";
    static const char disabled[] = "disabled";
    static const char psci[] = "psci";
    memset(blob, 0, sizeof(blob));
    pos = STRUCT_OFF;
    node("");
    node("cpus");
    prop32("#address-cells", 2u);
    node("cpu@0");
    prop("device_type", cpu, sizeof(cpu));
    prop64("reg", 0u);
    prop("enable-method", psci, sizeof(psci));
    end_node();
    node("cpu@1");
    prop("device_type", cpu, sizeof(cpu));
    if (second_reg_length == 4u) prop32("reg", (uint32_t)second_mpidr);
    else prop64("reg", second_mpidr);
    prop("status", disabled, sizeof(disabled));
    prop("enable-method", okay, sizeof(okay));
    end_node();
    end_node();
    end_node();
    token(9u);

    w32(blob, UINT32_C(0xd00dfeed));
    w32(blob + 4, TOTAL_SIZE);
    w32(blob + 8, STRUCT_OFF);
    w32(blob + 12, STRINGS_OFF);
    w32(blob + 16, 40u);
    w32(blob + 20, 17u);
    w32(blob + 24, 16u);
    w32(blob + 32, sizeof(strings));
    w32(blob + 36, pos - STRUCT_OFF);
    memcpy(blob + STRINGS_OFF, strings, sizeof(strings));
}
int main(void) {
    nusantara_arm64_fdt_cpu_t cpus[2];
    size_t count = 99u;
    make_fdt(1u, 8u);
    assert(nusantara_arm64_fdt_enumerate_cpus(
        blob, sizeof(blob), cpus, 2u, &count));
    assert(count == 2u);
    assert(cpus[0].mpidr == 0u && cpus[0].enabled == 1u && cpus[0].psci == 1u);
    assert(cpus[1].mpidr == 1u && cpus[1].enabled == 0u && cpus[1].psci == 0u);

    count = 99u;
    assert(!nusantara_arm64_fdt_enumerate_cpus(
        blob, sizeof(blob), cpus, 1u, &count));
    assert(count == 0u);

    make_fdt(0u, 8u);
    assert(!nusantara_arm64_fdt_enumerate_cpus(
        blob, sizeof(blob), cpus, 2u, &count));
    assert(count == 0u);

    make_fdt(1u, 4u);
    assert(!nusantara_arm64_fdt_enumerate_cpus(
        blob, sizeof(blob), cpus, 2u, &count));
    assert(count == 0u);

    make_fdt(1u, 8u);
    assert(!nusantara_arm64_fdt_enumerate_cpus(
        blob, 40u, cpus, 2u, &count));
    assert(count == 0u);

    /* A property-name offset into an unterminated strings block is malformed. */
    make_fdt(1u, 8u);
    w32(blob + 32u, 1u); /* First property name starts at offset zero: '#'. */
    assert(!nusantara_arm64_fdt_enumerate_cpus(
        blob, sizeof(blob), cpus, 2u, &count));
    assert(count == 0u);
    puts("Phase 197: bounded ARM64 FDT CPU topology enumeration: PASS");
    return 0;
}
