# Phase 188 — Remote Wakeup Queue and IPI Request

## Status

Bounded MPSC queue and RESCHEDULE notification adapter are implemented. The consumer contract is retry-safe: the target CPU peeks at the head, invokes its owner-CPU wakeup callback, and only releases the queue slot when the callback returns nonzero. A rejected/temporarily unavailable task remains queued for a later RESCHEDULE retry.

This still does **not** claim a complete cross-CPU scheduler wakeup or context switch. The callback must validate task ownership and lifecycle and perform the owner-local scheduler transition. QEMU `-smp 2` proof remains required.

## Contract

- Each online target CPU owns one cache-line-aligned queue.
- Multiple producer CPUs may enqueue nonzero task IDs concurrently.
- Exactly one consumer drains the queue: the target CPU.
- Queue storage is fixed-size (32 requests), bounded, allocation-free, and requires cache-coherent shared memory.
- A full queue returns an explicit status; callers must apply backpressure/retry rather than silently dropping a wakeup.
- Enqueue is separate from notification. Producers enqueue first, then send IPI RESCHEDULE. If SGI publication/transport fails, the request remains in the queue and notification can be retried without enqueueing the same request again.
- The IPI handler peeks at each request. A callback returning zero leaves that request at the head; a nonzero result acknowledges acceptance and allows the consumer to dequeue it.
- The IPI handler drains at most 32 accepted entries per invocation, keeping interrupt work bounded.

## Memory ordering

The MPSC sequence-slot algorithm reserves a slot with relaxed CAS, publishes its task ID with release sequence-store, and the target consumes it after acquire sequence-load. Slot reuse is published with release ordering. The enqueue/dequeue positions are monotonic 64-bit counters; the ring capacity is a power of two.

## Integration boundary

Install `nusantara_arm64_remote_wakeup_handle_ipi` as the IPI message callback with a `nusantara_arm64_remote_wakeup_dispatch_t` context containing the queue and owner-CPU callback. The callback runs on the queue owner and must validate task ownership/lifecycle before changing scheduler state. It must not mutate another CPU's run queue. If the task is not yet wakeable, return zero so the queue retains the request.

## Validation

Host tests cover queue capacity, FIFO order, zero-ID rejection, empty status, RESCHEDULE-only dispatch, retry-safe notification semantics, callback rejection/retry without losing a task ID, and a concurrent four-producer/one-consumer stress run (4,000 unique task IDs). QEMU `-smp 2` proof remains required before claiming SMP remote wakeup support.
