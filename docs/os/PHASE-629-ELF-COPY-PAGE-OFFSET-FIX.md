# Phase 629 — ELF copy page-offset correction

The Phase 624 loader copy loop calculated the in-page offset against a page-base variable that was not declared in that loop. Restore the page-alignment calculation from the current virtual address before computing the chunk length. This keeps each physical write within the current mapped page and makes the TypeScript source compile.

This is a correctness fix only; the transactional population API still depends on a real kernel-backed physical writer and is not itself proof of Ring 3 hardware execution.
