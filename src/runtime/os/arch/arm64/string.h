/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_ARM64_FREESTANDING_STRING_H
#define NUSANTARA_ARM64_FREESTANDING_STRING_H
#include <stddef.h>
void *memset(void *destination, int value, size_t count);
void *memcpy(void *destination, const void *source, size_t count);
void *memchr(const void *memory, int value, size_t count);
int memcmp(const void *left, const void *right, size_t count);
int strcmp(const char *left, const char *right);
size_t strlen(const char *text);
#endif
