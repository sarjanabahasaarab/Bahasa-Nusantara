# Phase 692 — Native system seed contract

## Purpose

The current x86_64 boot path reserves the Multiboot2 system-seed module, maps it through the bounded direct map, and mounts a read-only newc view. That is intentionally not a complete root filesystem and does not launch `/init`.

Phase 692 adds a small fail-closed metadata contract so the boot probe rejects an incomplete or mismatched seed instead of accepting any nonempty archive.

## Required metadata

After the ROFS mount, the native probe verifies:

- `/etc`, `/usr`, `/usr/share`, and `/usr/share/nusantara` are directories.
- `/etc/nusantara-release` identifies Nusantara OS, Indonesian language, NUSFS v3, and explicitly labels the archive as metadata-only.
- `/etc/locale.conf` contains `LANG=id_ID.UTF-8`.
- `/usr/share/nusantara/boot-status.txt` contains the expected seed status marker.

The checks use bounded archive-backed metadata pointers and reject non-regular files or files larger than 4 KiB.

## Validation

The standalone strict test builds valid and invalid newc fixtures, mounts each through ROFS, and verifies success for the valid seed and fail-closed behavior for a wrong locale. The native build links the same contract and invokes it after the ROFS mount during the boot probe.

## Explicit limitation

This phase does not add an executable `/init`, scheduler, process creation, writable root filesystem, persistent storage integration, or desktop. It validates the seed metadata contract only.
