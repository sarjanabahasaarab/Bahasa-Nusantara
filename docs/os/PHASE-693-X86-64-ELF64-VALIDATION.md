# Phase 693 — x86_64 static ELF64 validation contract

## Implemented

Adds a freestanding-friendly, allocation-free preflight parser for little-endian ELF64 `ET_EXEC` images targeting `EM_X86_64`. It returns a bounded load plan of at most 32 `PT_LOAD` segments and does not mutate an address space.

The validator checks ELF identity and header sizes, program-header table bounds, file ranges, user virtual-address bounds, power-of-two alignment and offset/address congruence, segment overlap, entry-point coverage by an executable segment, and W^X (write+execute is rejected). Dynamic and interpreter segments are explicitly unsupported.

Range validation occurs before overlap endpoint arithmetic, preventing attacker-controlled segment sizes from wrapping the address calculations.

## Validation

The standalone fixture covers valid images, wrong machine/class, truncated program-header tables, invalid file ranges, invalid alignment, W^X, overlapping segments, non-executable entry points, dynamic/interpreter segments, and null arguments. It is compiled with `-Wall -Wextra -Werror -pedantic`.

## Not yet implemented

This is validation only. It does not allocate or map user pages, copy segment contents, zero BSS, create a process, establish user stack/ABI state, switch privilege level, or execute a userspace program. Native boot integration must wait for a transactional x86_64 address-space mapping and rollback contract.
