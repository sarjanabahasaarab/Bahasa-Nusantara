# Phase 737 — System V process-entry contract correction

## Problem found
The earlier Ring 3 entry helper prepared RSP as stack_top - 8 and seeded a zero return slot. That layout is appropriate for a function-like entry convention, but it is not the initial process stack layout built in Phase 736. A System V AMD64 process entry receives RSP 16-byte aligned, with argc, argv, envp, and auxiliary-vector data beginning at RSP.

The old preflight accepted only the function-like layout, so a Phase 736 stack could not pass launch validation.

## Changes
- Expose the existing return-slot seeding function in the public header (it was implemented and tested but missing its declaration).
- Add an explicit SysV process-entry preparation API that consumes the validated Phase 736 stack descriptor.
- Mark process-entry frames separately from legacy function-like frames.
- Keep legacy entry preparation intact for existing callers.
- Update Ring 3 preflight to validate the correct RSP alignment and stack-top relationship for each mode.
- Add regression coverage for both modes and malformed SysV stack descriptors.

## Safety and limits
This is still preparation and validation only. It does not execute IRETQ, change CR3, update TSS, or perform scheduler context switching. The Phase 736 stack descriptor must come from a successful safe-copy write into the target process address space. Caller must serialize process and page-table lifetime.

## Validation
The relevant Phase 733 and Phase 734 test runners are already part of the native user-entry workflow. CI must pass before this change is considered validated.
