/** @license SPDX-License-Identifier: Apache-2.0
 * PHASE 620 — PMM final-extent to bitmap semantic oracle.
 *
 * Models the native Phase 89 rule: every managed frame starts reserved and
 * only complete pages in verified final extents become free. This is a
 * deterministic host-side oracle, not native hardware execution.
 */
import assert from 'node:assert/strict';
import {
  subtractNormalizedPhysicalReservations,
  type PhysicalMemoryReservation,
  type UsablePhysicalMemoryExtent,
} from '../../src/runtime/os/boot/multiboot2-memory-regions.js';

const PAGE = 0x1000n;
const MANAGED_LIMIT = 0x04000000n;
const MANAGED_FRAMES = Number(MANAGED_LIMIT / PAGE);

function extent(start: bigint, end: bigint): UsablePhysicalMemoryExtent {
  return { base: start, length: end - start, endExclusive: end };
}
function reservation(base: bigint, length: bigint): PhysicalMemoryReservation {
  return { base, length };
}
function pageTouchesReservation(frameBase: bigint, r: PhysicalMemoryReservation): boolean {
  const rEnd = r.base + r.length;
  return r.base < frameBase + PAGE && rEnd > frameBase;
}

// Deterministic PRNG: reproducible interval fuzzing without external packages.
let seed = 0x619620;
function random(max: number): number {
  seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
  return seed % max;
}

for (let trial = 0; trial < 300; trial++) {
  const candidates: UsablePhysicalMemoryExtent[] = [];
  let cursor = BigInt(random(8)) * PAGE;
  const candidateCount = 1 + random(6);
  for (let i = 0; i < candidateCount; i++) {
    cursor += BigInt(random(4)) * PAGE;
    const length = BigInt(1 + random(12)) * PAGE;
    candidates.push(extent(cursor, cursor + length));
    cursor += length;
  }
  const reservations: PhysicalMemoryReservation[] = [];
  const reservationCount = random(18);
  for (let i = 0; i < reservationCount; i++) {
    const base = BigInt(random(180)) * PAGE + BigInt(random(Number(PAGE)));
    const length = BigInt(1 + random(5)) * PAGE + BigInt(random(Number(PAGE)));
    reservations.push(reservation(base, length));
  }

  const finalExtents = subtractNormalizedPhysicalReservations(candidates, reservations);
  const bitmap = new Uint8Array(MANAGED_FRAMES);
  bitmap.fill(1); // 1 = reserved; only verified final extents may clear it.

  for (const range of finalExtents) {
    const start = Number(range.base / PAGE);
    const end = Number(range.endExclusive / PAGE);
    for (let frame = start; frame < end && frame < MANAGED_FRAMES; frame++) bitmap[frame] = 0;
  }

  for (let frame = 0; frame < 180; frame++) {
    const base = BigInt(frame) * PAGE;
    const inCandidate = candidates.some(c => c.base <= base && c.endExclusive >= base + PAGE);
    const blocked = reservations.some(r => pageTouchesReservation(base, r));
    const expectedReserved = !(inCandidate && !blocked);
    assert.equal(bitmap[frame], expectedReserved ? 1 : 0,
      `trial ${trial}, frame ${frame}: bitmap must be free only inside unreserved candidate pages`);
  }
}

// High physical extents are never represented by this 64 MiB bootstrap bitmap.
const high = subtractNormalizedPhysicalReservations(
  [extent(MANAGED_LIMIT, MANAGED_LIMIT + 0x8000n)],
  [],
);
const bitmapHigh = new Uint8Array(MANAGED_FRAMES).fill(1);
for (const range of high) {
  for (let frame = Number(range.base / PAGE);
       frame < Number(range.endExclusive / PAGE) && frame < MANAGED_FRAMES; frame++) bitmapHigh[frame] = 0;
}
assert.ok(bitmapHigh.every(bit => bit === 1),
  'extents at and above 64 MiB must not make any bootstrap bitmap frame free');

console.log('Phase 620: 300 deterministic PMM bitmap semantic trials passed.');
