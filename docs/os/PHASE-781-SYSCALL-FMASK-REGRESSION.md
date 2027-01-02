# Phase 781 — Hardware SYSCALL FMASK regression

## Coverage

Adds a reproducible TypeScript regression that generates the actual x86 bootstrap bytecode and asserts the exact WRMSR sequence writes IA32_FMASK (MSR 0xC0000084) with value 0x00077700. The mask clears TF, IF, DF, IOPL, NT, RF, VM and AC on SYSCALL entry. The test also checks the SWAPGS; CLD entry prologue.

## Execution

Run:

```sh
npm run test:syscall-fmask-policy-v781
```

This is a structural bytecode test, not a substitute for QEMU execution. The existing boot and Ring 3 syscall QEMU workflows remain authoritative for runtime behavior.
