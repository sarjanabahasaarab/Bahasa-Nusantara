/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_PIT8254_H
#define NUSANTARA_X86_64_NATIVE_PIT8254_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_PIT8254_CHANNEL0 0x40u
#define NUS_X86_64_PIT8254_COMMAND 0x43u
#define NUS_X86_64_PIT8254_BASE_HZ 1193182u
typedef struct nus_x86_64_pit8254_ops {
 void *context;
 int (*write8)(void *,uint16_t,uint8_t);
} nus_x86_64_pit8254_ops;
typedef struct nus_x86_64_pit8254 {
 const nus_x86_64_pit8254_ops *ops;
 uint32_t requested_hz;
 uint32_t actual_hz;
 uint16_t divisor;
 uint8_t initialized;
 uint8_t reserved;
} nus_x86_64_pit8254;
/* Configure channel 0, mode 3, binary, low byte then high byte. */
int nus_x86_64_pit8254_init(nus_x86_64_pit8254 *,const nus_x86_64_pit8254_ops *);
int nus_x86_64_pit8254_set_frequency(nus_x86_64_pit8254 *,uint32_t frequency_hz);
#ifdef __cplusplus
}
#endif
#endif
