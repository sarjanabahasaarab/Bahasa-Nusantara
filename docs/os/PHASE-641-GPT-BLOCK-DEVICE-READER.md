# Phase 641 — GPT discovery from a native block device

Adds a read-only GPT discovery API that consumes the existing native block-device contract and caller-owned scratch buffers. It reads LBA 0, validates the protective MBR, reads primary and backup GPT headers, validates their geometry and CRCs, reads each entry array from its own declared LBA, validates both copies as a consistent pair, and resolves the requested PARTUUID.

The protective MBR check requires the 0x55AA signature, one non-hybrid 0xEE entry beginning at LBA 1 with the expected saturated length, and no other legacy partition entries. The reader accepts logical sectors from 512 to 4096 bytes, power-of-two only. It never writes to the disk or allocates memory.

All five workspace buffers must be caller-provided, large enough and mutually disjoint from one another, the device object and the output object. The selected partition is returned only after all on-disk structures validate. I/O failures, malformed protective MBR, invalid GPT copies, insufficient workspace and missing PARTUUID are distinct results.

Tests use a 100-sector mock disk with a protective MBR and reciprocal GPT copies, verify a PARTUUID resolves to the expected exact LBA range, and inject invalid MBR, read failure and undersized workspace conditions.

This still does not initialize a physical controller or mount the root filesystem. The hardware driver must first publish a trusted `nus_block_device`; the next stage can wrap the resolved range with `nus_partition_block_device_init`, then run NUSFS journal recovery and mount validation on that partition-relative slice.
