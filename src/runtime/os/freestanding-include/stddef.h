/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_FREESTANDING_STDDEF_H
#define NUSANTARA_FREESTANDING_STDDEF_H
typedef __SIZE_TYPE__ size_t;
typedef __PTRDIFF_TYPE__ ptrdiff_t;
typedef __WCHAR_TYPE__ wchar_t;
#define NULL ((void *)0)
#define offsetof(type, member) __builtin_offsetof(type, member)
#define SIZE_MAX __SIZE_MAX__
#endif
