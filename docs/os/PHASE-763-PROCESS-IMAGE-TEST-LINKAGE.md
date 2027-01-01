# Phase 763 — Process-image integration test linkage

Phase 762 made the native process-image coordinator call the Phase 736
System V AMD64 stack builder. The Phase 732 integration test runner compiled
the process-image source but did not link the Phase 736 implementation.

This phase adds `native-process-stack-abi.c` to the Phase 732 test link
command. Without it, the integration test would fail at link time with an
unresolved `nus_x86_64_process_stack_abi_build` symbol.

No runtime behavior changes. The purpose is to ensure the integration test
actually links and exercises the combined ELF image and initial stack code.
CI remains the source of truth for the result.
