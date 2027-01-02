# Phase 823 — Ring-3 invalid kernel physical-width regression

## Finding

The Phase 734 Ring-3 launch-preflight test configured
`kernel.physical_address_bits = 53` and expected
`NUS_X86_64_LAUNCH_IMAGE_MISMATCH`.

The implementation rejects an unsupported kernel physical-address width
(`< 12` or `> 52`) before checking whether the ELF and user-stack allocator
widths match the kernel width. Its documented and intended status for this
invalid kernel configuration is therefore
`NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID`.

## Change

- Correct the regression assertion to expect
  `NUS_X86_64_LAUNCH_KERNEL_STACK_INVALID`.
- Assert that the launch packet remains cleared after rejection.

## Validation boundary

This change aligns the test with the existing validation order; it does not
change runtime behavior or broaden supported physical-address widths.
No local test execution is claimed in this change. CI results must be checked
on the pull request before treating the test as passing.
