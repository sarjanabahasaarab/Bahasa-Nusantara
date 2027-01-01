# Phase 765 — Ring-3 preflight mapped-page validation

## Security issue

The previous launch preflight validated that user RIP and RSP were in the canonical lower-half user range, but did not prove that RIP belonged to a committed executable ELF page or that RSP belonged to a mapped user stack page.

## Change

The preflight now:
- scans committed ELF page metadata and requires the entry RIP to be inside a mapped executable page;
- requires the initial RSP to belong to a mapped user-stack page;
- checks a representative upper word of the minimal System V initial stack is also inside the mapped stack; and
- retains existing address-space identity, selector, RFLAGS, kernel-stack and installed TSS.RSP0 checks.

The Phase 734 test now rejects an unmapped executable address, an RSP outside the user stack, and an unmapped user stack page.

## Boundary

This remains a preflight validator. It does not load CR3, perform IRETQ, enable syscall MSRs, or claim that /init executes.
