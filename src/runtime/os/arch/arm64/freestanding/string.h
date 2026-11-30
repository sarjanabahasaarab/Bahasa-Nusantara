/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_FREESTANDING_STRING_H
#define NUSANTARA_FREESTANDING_STRING_H
#include <stddef.h>
void *memset(void *, int, size_t);
void *memcpy(void *, const void *, size_t);
void *memchr(const void *, int, size_t);
int strcmp(const char *, const char *);
int memcmp(const void *, const void *, size_t);
#endif
