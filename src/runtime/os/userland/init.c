/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Minimal native x86_64 NUSANTARA init payload.
 *
 * This is a freestanding ELF64 executable artifact. It is deliberately not
 * described as launched by the current kernel: boot-time user-process loading
 * from the mounted initramfs is a separate integration step.
 */
typedef unsigned long nus_word;
static long nus_syscall2(nus_word number, nus_word first, nus_word second) {
    register nus_word rax __asm__("rax") = number;
    register nus_word rdi __asm__("rdi") = first;
    register nus_word rsi __asm__("rsi") = second;
    __asm__ volatile ("syscall"
        : "+a"(rax)
        : "D"(rdi), "S"(rsi)
        : "rcx", "r11", "memory");
    return (long)rax;
}
__attribute__((noreturn, used, section(".text.start")))
void _start(void) {
    static const char message[] = "NUSANTARA_INIT_PAYLOAD_READY\\r\\n";
    (void)nus_syscall2(6u, (nus_word)message, sizeof(message) - 1u);
    (void)nus_syscall2(1u, 0u, 0u);
    for (;;) __asm__ volatile ("pause");
}
