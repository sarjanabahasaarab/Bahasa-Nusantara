# Phase 736 — System V AMD64 initial process stack

## Purpose
Creates the minimal initial stack image expected at ELF process entry, distinct from a normal C function-call stack.

## Layout
At the 16-byte-aligned initial RSP:
- argc = 0
- argv[0] = NULL
- envp[0] = NULL
- auxv[0] = { AT_NULL, 0 }

The builder reserves 48 bytes so RSP is 16-byte aligned and writes the five ABI words plus one zeroed 64-bit alignment-padding word through a caller-provided safe user-memory copy callback.

## Safety
The callback must translate/copy into the target process address space; the builder never dereferences a user virtual address. Output is marked ready only after the complete write succeeds. If the callback partially writes then fails, caller must discard or re-zero the fresh stack before retrying.

## Scope
This is the minimal no-argument/no-environment stack. It does not yet populate argv/envp strings, platform-specific auxiliary vector entries, ELF interpreter state, or scheduler context, and it does not execute IRETQ.

## Tests
Covers exact layout, alignment, invalid ranges, missing callback, and write failure.
