# Phase 764 — Process image to Ring-3 entry descriptor integration

The process-image integration test now links the native Ring-3 user-entry
descriptor builder and exercises it immediately after a successful ELF64 +
guarded stack + System V initial stack build.

The test checks:
- entry RIP equals the validated ELF entry point;
- CS/SS match the native GDT Ring-3 selectors;
- RFLAGS uses the conservative initial mask;
- RSP equals the prepared System V initial stack pointer;
- the entry descriptor is marked ready only through the existing SysV stack
  validation path; and
- the SysV path does not invent a return-slot address.

This is a hosted integration test of existing components. It does not activate
CR3, install TSS.RSP0, execute IRETQ, or prove that the kernel launches /init.
