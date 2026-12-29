# Phase 702 — Native x86-64 Exception Dispatcher

Adds an allocation-free C dispatcher for native exception frames. It validates
the vector range, code selector, CPL, and fixed RFLAGS bit before routing.

- CPL 3 frames go to the user-fault callback for process isolation/termination.
- CPL 0 frames go to the kernel-fatal callback. Production callback must not
  return; a returning callback still yields KERNEL_FATAL, never IRETQ recovery.
- Vector 14 obtains CR2 through a platform callback. Other vectors do not read it.
- No allocation, sleeping, or locks are performed.

The saved RSP and SS tail exists only after a privilege-level transition. The
platform must bridge the Phase 701 assembly entry symbol to this API using a
CPU-local dispatcher instance. This phase does not install that bridge, switch
address spaces, alter IDT gates, or claim hardware recovery.

Validation: sh pengujian/os/uji_x86_64_native_exception_dispatcher_fase702.sh

## Phase 703 correction

The dispatcher now validates the complete code-segment selector for each
privilege level: CPL0 must use the kernel code selector (0x08), and CPL3
must use the user code selector (0x23). A selector with RPL0 but pointing to
the kernel data descriptor is rejected. The ISR common entry also executes
CLD before calling C, satisfying the System V AMD64 ABI direction-flag
requirement; the original saved RFLAGS remains on the CPU frame for IRETQ.
