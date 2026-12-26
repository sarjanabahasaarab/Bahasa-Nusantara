# Phase 640 — GPT PARTUUID partition resolver

Extends the native GPT reader with a resolver that accepts a canonical PARTUUID string and returns the matching active partition's type GUID, unique GUID, first/last LBA and block count.

The resolver first validates the primary and backup GPT headers and entry arrays as a reciprocal pair. It then converts canonical UUID byte order into the mixed-endian on-disk GPT GUID representation and searches only active entries. It rejects malformed UUID strings using an explicit input length, returns a dedicated not-found status, and publishes the output only after a validated unique-GUID match.

This phase is a memory-buffer resolver. It does not read GPT sectors from a physical disk, validate the protective MBR, create a partition block-device slice, or mount NUSFS. Those operations remain the next integration step: read both GPT copies through a trusted block device, verify the protective MBR and device identity, resolve the root PARTUUID, create a bounded partition-relative block-device view, and pass that view to filesystem recovery/mount.

Tests cover mixed-endian UUID conversion, exact LBA range/block count, invalid input length, and a valid-but-unmatched PARTUUID, in addition to the existing primary/backup CRC, reciprocity, geometry, duplicate GUID and overlap checks.
