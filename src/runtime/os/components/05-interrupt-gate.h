#ifndef NUSANTARA_COMPONENT_05_INTERRUPT_GATE_H
#define NUSANTARA_COMPONENT_05_INTERRUPT_GATE_H
#include <stdint.h>
typedef struct { uint16_t offset_low; uint16_t selector; uint8_t ist; uint8_t attributes; uint16_t offset_mid; uint32_t offset_high; uint32_t reserved; } nus_idt_gate64;
int nus_idt_gate_build(nus_idt_gate64 *gate,uint64_t handler,uint16_t code_selector,uint8_t ist,uint8_t privilege);
#endif
