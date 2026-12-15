# Phase 188 — Remote Wakeup Queue and IPI Request

## Status

Bounded MPSC queue and RESCHEDULE notification adapter are implemented. The consumer contract is retry-safe: the target CPU peeks at the head, invokes its owner-CPU wakeup callback, and only releases the queue slot when the callback returns nonzero. A rejected/temporarily unavailable task remains queued for a later RESCHEDULE retry.

The owner-CPU scheduler adapter is now implemented in `scheduler-local.c`: it validates the active per-CPU scheduler binding, transitions BLOCKED tasks to READY, accepts already READY/RUNNING tasks idempotently, and discards unknown or TERMINATED task IDs. A wrong-CPU or invalid binding returns RETRY without mutating the run queue.

This still does **not** claim a complete cross-CPU scheduler wakeup or context switch. The QEMU `-smp 2` proof remains required.

## Contract

- Each online target CPU owns one cache-line-aligned queue.
- Queue storage is zero-initialized and initialized exactly once. Initialization first atomically claims the zero magic field with an INITIALIZING marker; producers reject the queue until all slots are prepared and the final magic is release-published. Reinitialization is rejected so a live queue cannot silently lose pending wakeups. Teardown must quiesce every producer and consumer before storage is reclaimed.
- Multiple producer CPUs may enqueue nonzero task IDs concurrently.
- Exactly one consumer drains the queue: the target CPU.
- Queue storage is fixed-size (32 requests), bounded, allocation-free, and requires cache-coherent shared memory.
- A full queue returns an explicit status; callers must apply backpressure/retry rather than silently dropping a wakeup.
- Enqueue is separate from notification. Producers enqueue first, then send IPI RESCHEDULE. If SGI publication/transport fails, the request remains in the queue and notification can be retried without enqueueing the same request again.
- The IPI handler first checks `percpu_current()->logical_id` against the dispatch binding `owner_logical_id`; a missing or mismatched CPU fails closed without peeking, calling the task callback, or dequeuing. It then peeks at each request. A callback has three outcomes: RETRY leaves the request at the head; ACCEPT acknowledges a successful owner-CPU wakeup; DISCARD removes a definitively stale/terminal request so it cannot permanently block later valid requests.
- The IPI handler drains at most 32 accepted entries per invocation, keeping interrupt work bounded. An empty queue is a successfully handled no-op so a coalesced/spurious RESCHEDULE can be acknowledged; a callback RETRY or a still-nonempty queue returns unhandled so the mailbox pending bit is restored for another attempt.

## Memory ordering

The MPSC sequence-slot algorithm reserves a slot with relaxed CAS, publishes its task ID with release sequence-store, and the target consumes it after acquire sequence-load. Slot reuse is published with release ordering. The enqueue/dequeue positions are monotonic 64-bit counters; the ring capacity is a power of two.

## Integration boundary

Build a `nusantara_arm64_remote_wakeup_dispatch_t` with the queue, owner-CPU callback, callback context, and immutable `owner_logical_id`. Then call `nusantara_arm64_remote_wakeup_bind_ipi_dispatch()` on that owner CPU to atomically validate and populate the `nusantara_arm64_ipi_dispatch_t` chain. Pass that IPI dispatch as the context to `nusantara_arm64_smp_ipi_local_enable()`, with `nusantara_arm64_ipi_handle_sgi` as the IRQ runtime handler. The helper validates the initialized queue, ready mailbox, matching mailbox/owner logical ID, active owner CPU, and SGI INTID before writing any dispatch fields. The scheduler adapter should be `nusantara_arm64_scheduler_local_remote_wakeup` with the target CPU's `nusantara_arm64_scheduler_local_t` as callback context.

Task IDs are monotonic and must not be reused within the lifetime of the scheduler/queue; scheduler reinitialization must quiesce producers and reset the queue together. Do not route a task ID to a different CPU's scheduler: per-CPU task IDs are scoped to their owning scheduler instance.

## Validation

Host tests cover queue capacity, FIFO order, zero-ID rejection, empty status, RESCHEDULE-only dispatch, retry-safe notification semantics, non-owner CPU rejection without queue mutation, callback rejection/retry without losing a task ID, stale-head discard allowing a valid request behind it to progress, and a concurrent four-producer/one-consumer stress run (4,000 unique task IDs). The per-CPU scheduler contract test additionally verifies BLOCKED-to-READY transition, idempotent READY acceptance, stale/terminal discard, and wrong-CPU retry without mutation. The Phase 188 integration test verifies the complete mailbox pending-bit → IPI SGI dispatcher → remote-wakeup consumer chain and rejects dispatch binding from a non-owner CPU. QEMU `-smp 2` proof remains required before claiming SMP remote wakeup support.

## Phase 192 — Stale request handling

The callback result is tri-state. A transient refusal retains the queue head; a definitive stale/terminal ID can be discarded by the owner CPU. This avoids permanent FIFO head-of-line blocking without treating transient scheduler states as stale. The callback must use the target scheduler as the authority: unknown IDs may be discarded only while task IDs are guaranteed not to be reused. The scheduler's monotonic task IDs satisfy this within one scheduler lifetime; teardown/reinitialization must quiesce producers and reset the queue as one lifecycle operation.
