# Phase 770 — Link native process-image modules into the kernel payload

## Finding

The hosted tests and freestanding compile workflow covered the native ELF64
PMM backend, user stack, System V initial stack, process-image coordinator,
user-entry descriptor, Ring-3 launch preflight, and native GDT/TSS manager.
However, `scripts/build-kernel-native.ts` only linked the earlier bounded
ELF64 loader into the native kernel payload.

## Change

The native kernel build now compiles and links:
- `native-elf64-pmm-backend.c`
- `native-user-stack.c`
- `native-process-stack-abi.c`
- `native-process-image.c`
- `native-user-entry.c`
- `ring3-launch-preflight.c`
- `native-gdt-tss.c`

The build verifies representative exported symbols with `llvm-readelf` and
records the module-link state in the native build manifest.

## Runtime boundary

Linking is not activation. The bootstrap still does not create the required
live PMM/frame-resolver/page-table callback objects, build a process from the
initramfs `/init` file, activate its CR3, install a process-specific TSS.RSP0,
or execute IRETQ. The manifest explicitly records
`nativeProcessLaunchInvokedAtRuntime: false`.

## Validation

The PR must pass repository static checks, the native kernel build, and QEMU
boot validation. No Ring-3 runtime execution is claimed by this phase.
