/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_PORT_IO_H
#define NUSANTARA_X86_64_NATIVE_PORT_IO_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Privileged x86 port I/O. Call only from kernel mode on x86-64. */
static inline uint8_t nus_x86_64_inb(uint16_t port) {
 uint8_t value;
 __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port) : "memory");
 return value;
}
static inline void nus_x86_64_outb(uint16_t port,uint8_t value) {
 __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port) : "memory");
}
static inline void nus_x86_64_io_wait(void) {
 nus_x86_64_outb(0x80u,0u);
}
#ifdef __cplusplus
}
#endif
#endif
