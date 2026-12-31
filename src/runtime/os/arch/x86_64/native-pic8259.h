/* SPDX-License-Identifier: Apache-2.0 */
#ifndef NUSANTARA_X86_64_NATIVE_PIC8259_H
#define NUSANTARA_X86_64_NATIVE_PIC8259_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define NUS_X86_64_PIC_MASTER_COMMAND 0x20u
#define NUS_X86_64_PIC_MASTER_DATA 0x21u
#define NUS_X86_64_PIC_SLAVE_COMMAND 0xa0u
#define NUS_X86_64_PIC_SLAVE_DATA 0xa1u
#define NUS_X86_64_PIC_MASTER_VECTOR 0x20u
#define NUS_X86_64_PIC_SLAVE_VECTOR 0x28u
#define NUS_X86_64_PIC_IRQ_COUNT 16u
typedef struct nus_x86_64_pic8259_ops {
 void *context;
 int (*read8)(void *,uint16_t,uint8_t *);
 int (*write8)(void *,uint16_t,uint8_t);
 void (*io_wait)(void *);
} nus_x86_64_pic8259_ops;
typedef struct nus_x86_64_pic8259 {
 const nus_x86_64_pic8259_ops *ops;
 uint16_t mask;
 uint8_t master_vector,slave_vector,initialized;
 uint8_t reserved;
} nus_x86_64_pic8259;
/* Remaps both PICs to vectors 0x20..0x2f and leaves all IRQs masked. */
int nus_x86_64_pic8259_init(nus_x86_64_pic8259 *,const nus_x86_64_pic8259_ops *);
/* Unmask/mask IRQ 0..15. IRQ2 is automatically unmasked for slave IRQs. */
int nus_x86_64_pic8259_set_mask(nus_x86_64_pic8259 *,uint8_t irq,uint8_t masked);
/* Send EOI for a delivered IRQ. Slave EOI is sent before master cascade EOI. */
int nus_x86_64_pic8259_eoi(nus_x86_64_pic8259 *,uint8_t irq);
#ifdef __cplusplus
}
#endif
#endif
