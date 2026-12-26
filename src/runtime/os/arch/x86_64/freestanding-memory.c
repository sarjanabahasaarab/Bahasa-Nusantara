/* SPDX-License-Identifier: Apache-2.0
 * Minimal freestanding memory primitives for the native x86_64 kernel payload.
 */
#include <stddef.h>
#include <stdint.h>

void *memset(void *destination, int value, size_t count) {
    unsigned char *out = (unsigned char *)destination;
    size_t i;
    for (i = 0u; i < count; ++i) out[i] = (unsigned char)value;
    return destination;
}

void *memcpy(void *destination, const void *source, size_t count) {
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;
    size_t i;
    for (i = 0u; i < count; ++i) out[i] = in[i];
    return destination;
}

void *memmove(void *destination, const void *source, size_t count) {
    unsigned char *out = (unsigned char *)destination;
    const unsigned char *in = (const unsigned char *)source;
    if (out == in || count == 0u) return destination;
    if ((uintptr_t)out < (uintptr_t)in ||
        (uintptr_t)out - (uintptr_t)in >= count) {
        size_t i;
        for (i = 0u; i < count; ++i) out[i] = in[i];
    } else {
        while (count != 0u) {
            --count;
            out[count] = in[count];
        }
    }
    return destination;
}

int memcmp(const void *left, const void *right, size_t count) {
    const unsigned char *a = (const unsigned char *)left;
    const unsigned char *b = (const unsigned char *)right;
    size_t i;
    for (i = 0u; i < count; ++i) {
        if (a[i] != b[i]) return (int)a[i] - (int)b[i];
    }
    return 0;
}

void *memchr(const void *memory, int value, size_t count) {
    const unsigned char *bytes = (const unsigned char *)memory;
    size_t i;
    for (i = 0u; i < count; ++i) {
        if (bytes[i] == (unsigned char)value) return (void *)(bytes + i);
    }
    return NULL;
}
