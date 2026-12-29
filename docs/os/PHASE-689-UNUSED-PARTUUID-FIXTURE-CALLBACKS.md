# Phase 689 — Remove unused fixture callbacks

## Root cause

After Phase 688 prevented the nested PARTUUID fixture from defining a second `main`, strict compilation advanced and exposed three callbacks in the included fixture that the VirtIO integration test does not use: `parent_read`, `parent_write`, and `parent_flush`. The integration test exercises the VirtIO adapter's callbacks instead. With `-Werror`, these unused static functions fail compilation.

## Fix

Remove only those three obsolete callbacks from the reusable PARTUUID fixture. Keep the backing disk image, GPT construction, NUSFS formatting helpers, and the standalone PARTUUID test entry point unchanged.

## Validation

The Phase 689 workflow runs the complete strict VirtIO -> GPT PARTUUID -> NUSFS v3 root mount integration test. Existing Phase 685/686/687 workflows are also triggered by the fixture change.
