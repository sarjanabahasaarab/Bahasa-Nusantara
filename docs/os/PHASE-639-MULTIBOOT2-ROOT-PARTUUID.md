# Phase 639 — Multiboot2 root PARTUUID boot contract

Adds a bounded parser for the Multiboot2 information block's command-line tag. It validates the MBI header, total-size alignment, reserved field, every tag length and alignment, the exact end tag, and command-line termination/padding.

The parser accepts at most one `root=PARTUUID=<canonical-UUID>` argument. UUID length, hyphen positions and hexadecimal characters are validated. Duplicate command-line tags, duplicate root selectors, unsupported `root=` selectors, malformed UUIDs, unterminated command lines and malformed MBI/tag boundaries fail closed. Output is copied from a local candidate only after complete validation, so failures never partially modify the caller's result.

The native x86_64 bootstrap now passes the kernel-owned copy at physical address 0x260000 and its bounded 64 KiB capacity to the native boot callback. The callback runs this parser before the boot sentinel. The PC installer boot test verifies the parser sees the actual root PARTUUID passed by GRUB in both BIOS and OVMF UEFI boots; the live ISO path verifies the explicit unset-root state. The parser still does not dereference an arbitrary physical address, probe a disk, resolve the PARTUUID to a GPT partition, or mount NUSFS. Those remain subsequent native block-device and root-mount integration work.

Tests compile with strict C11 warnings-as-errors and cover valid and absent selectors, unsupported root forms, invalid UUIDs, duplicate selectors/tags, unterminated strings, non-zero padding, and malformed MBI/tag sizes.
