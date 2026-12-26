# Phase 639 — Multiboot2 root PARTUUID boot contract

Adds a bounded parser for the Multiboot2 information block's command-line tag. It validates the MBI header, total-size alignment, reserved field, every tag length and alignment, the exact end tag, and command-line termination/padding.

The parser accepts at most one `root=PARTUUID=<canonical-UUID>` argument. UUID length, hyphen positions and hexadecimal characters are validated. Duplicate command-line tags, duplicate root selectors, unsupported `root=` selectors, malformed UUIDs, unterminated command lines and malformed MBI/tag boundaries fail closed. Output is copied from a local candidate only after complete validation, so failures never partially modify the caller's result.

The input is a bounded, already-copied MBI byte buffer. The API does not dereference a physical address, probe a disk, resolve a PARTUUID to a partition, or mount the root filesystem. The existing bootstrap currently saves the Multiboot2 information pointer in its reserved state block; a later integration phase must pass the copied MBI into this parser and connect the selected PARTUUID to validated GPT discovery and the native block-device stack.

Tests compile with strict C11 warnings-as-errors and cover valid and absent selectors, unsupported root forms, invalid UUIDs, duplicate selectors/tags, unterminated strings, non-zero padding, and malformed MBI/tag sizes.
