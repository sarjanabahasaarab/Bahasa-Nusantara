# SSA async callee symbol — typed identity check

Follow-up hardening for the Phase 608 fix. The SSA verifier now recognizes a function symbol using the imported `NIRFunction` class identity (`instanceof`) rather than comparing the JavaScript constructor name string. This avoids relying on a minifiable/renamable runtime name while preserving the narrow exception: only operand zero of `async.start` may be a function symbol; all other operands remain subject to SSA dominance and ordering checks.

Validation is required through Phase 46 concurrency NIR test, Phase 43 NIR suite, static/type checks, and QEMU CI.
