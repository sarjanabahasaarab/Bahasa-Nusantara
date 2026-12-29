# Phase 694 — x86_64 user page-table mappings

## Changes

The existing x86_64 page-table transaction now supports user-accessible 4 KiB mappings without introducing a second paging implementation.

- New intermediate tables created for user mappings carry the USER permission.
- Existing supervisor-only intermediate branches are rejected with CONFLICT; they are never silently widened.
- Leaf mappings carry USER and either writable+NX (data) or read-only+executable (code).
- Writable+executable and invalid boolean arguments are rejected.
- Unmapping verifies the expected USER/RW/NX policy before removing the mapping.
- Existing MMIO and kernel-stack mapping paths retain their supervisor-only policy.

## Validation

The Phase 591 strict C11 host contract test is extended with user mapping assertions covering USER propagation at all three intermediate levels and the leaf, executable read-only mapping, writable NX mapping, W^X rejection, and refusal to promote a pre-existing supervisor-only hierarchy.

The existing Phase 591 workflow compiles the same page-table implementation and test using `-Wall -Wextra -Werror -pedantic`.

## Scope boundary

This is a page-table mapping primitive, not a complete process address-space manager. It does not allocate or own user data frames, create process objects, load ELF segments, set up user stacks, switch CR3, configure TSS/IST, or transition to ring 3. Callers must retain data-frame ownership and serialize page-table mutations using the existing guard contract.
