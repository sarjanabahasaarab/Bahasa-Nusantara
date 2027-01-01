# Phase 762 — Native process image and System V initial stack integration

## Scope

Phase 736 already provided a bounded minimal System V AMD64 initial stack
builder (argc=0, empty argv/envp, AT_NULL). Phase 732 created the ELF64 image
and mapped a guarded user stack, but those two components were not composed.
This phase adds an explicit process-image creation path that performs both
operations in order.

## API

`nus_x86_64_process_image_create_with_stack_abi`:

1. Loads the ELF64 image using the existing transactional PMM backend.
2. Creates the guarded user RW/NX stack using the existing stack manager.
3. Calls the Phase 736 stack ABI builder with the actual mapped stack bounds.
4. Uses a caller-supplied safe user-memory writer callback; it never casts a
   user virtual address into a kernel pointer.
5. If stack ABI initialization fails, destroys the stack and ELF image.
6. Reports cleanup failure distinctly so the caller does not mistake a
   partially reclaimed image for a clean failure.

The process image retains the resulting initial RSP/argc/argv/envp/auxv
metadata until teardown.

## Validation

The Phase 732 hosted integration test now verifies:
- successful ELF + guarded stack + aligned initial ABI stack composition;
- the six initial words (argc, argv NULL, envp NULL, AT_NULL, value, padding);
- complete resource rollback when the user-memory writer fails.

The Phase 729 workflow already compiles the process image and runs the Phase
732 test. This phase does not perform IRETQ, enable Ring 3, configure syscall
MSRs, or claim that `/init` has executed.
