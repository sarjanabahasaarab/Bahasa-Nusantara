/** @license SPDX-License-Identifier: Apache-2.0
 * PHASE 619 — PMM reservation subtraction oracle regression.
 *
 * Exercises the pure reference algorithm with adversarial interval layouts.
 * This validates the TypeScript oracle, not native boot execution or hardware.
 */
import assert from 'node:assert/strict';
import {
  subtractNormalizedPhysicalReservations,
  type PhysicalMemoryReservation,
  type UsablePhysicalMemoryExtent,
} from '../../src/runtime/os/boot/multiboot2-memory-regions.js';

const page = 0x1000n;
const extent = (start: bigint, end: bigint): UsablePhysicalMemoryExtent => ({
  base: start, length: end - start, endExclusive: end,
});
const reservation = (base: bigint, length: bigint): PhysicalMemoryReservation => ({
  base, length,
});

const candidates = [extent(0x100000n, 0x110000n)];
const exclusions = [
  reservation(0x102000n, 0x1000n),
  reservation(0x104000n, 0x2000n),
  reservation(0x105000n, 0x3000n), // overlaps and extends prior reservation
  reservation(0x10f001n, 0x1n),    // unaligned: blocks the touched final page
];
const result = subtractNormalizedPhysicalReservations(candidates, exclusions);
assert.deepEqual(result, [
  extent(0x100000n, 0x102000n),
  extent(0x103000n, 0x104000n),
  extent(0x108000n, 0x10f000n),
], 'overlapping and unaligned exclusions must be merged and subtracted');

const adjacent = subtractNormalizedPhysicalReservations(
  [extent(0x200000n, 0x208000n)],
  [reservation(0x202000n, 0x1000n), reservation(0x203000n, 0x1000n)],
);
assert.deepEqual(adjacent, [
  extent(0x200000n, 0x202000n),
  extent(0x204000n, 0x208000n),
], 'adjacent exclusions must not create a usable gap');

assert.deepEqual(
  subtractNormalizedPhysicalReservations(
    [extent(0x300000n, 0x304000n)],
    [reservation(0x2ff000n, 0x1000n), reservation(0x304000n, 0x1000n)],
  ),
  [extent(0x300000n, 0x304000n)],
  'reservations that only touch candidate boundaries must not subtract candidate pages',
);

assert.deepEqual(
  subtractNormalizedPhysicalReservations([extent(0x400000n, 0x404000n)], []),
  [extent(0x400000n, 0x404000n)],
  'no exclusions must preserve the candidate',
);
assert.deepEqual(
  subtractNormalizedPhysicalReservations([extent(0x500000n, 0x504000n)], [
    reservation(0x4ff000n, 0x6000n),
  ]),
  [],
  'an exclusion covering the whole candidate must remove it',
);
assert.deepEqual(
  subtractNormalizedPhysicalReservations([], [reservation(0x600000n, page)]),
  [],
  'no candidates must produce no extents',
);

assert.throws(
  () => subtractNormalizedPhysicalReservations(
    [extent(0x700000n, 0x704000n)],
    [reservation(0x700000n, page)],
    { maxOutputExtents: 0 },
  ),
  /Kapasitas tabel hasil/,
  'output capacity exhaustion must fail closed',
);
assert.throws(
  () => subtractNormalizedPhysicalReservations(
    [extent(0x704000n, 0x700000n)],
    [],
  ),
  /Kandidat #0/,
  'reversed candidate intervals must be rejected',
);
assert.throws(
  () => subtractNormalizedPhysicalReservations(
    [extent(0x800001n, 0x804000n)],
    [],
  ),
  /Kandidat #0/,
  'unaligned candidate intervals must be rejected',
);
assert.throws(
  () => subtractNormalizedPhysicalReservations(
    [extent(0x900000n, 0x904000n)],
    [reservation((1n << 64n) - 0x800n, 0x1000n)],
  ),
  /melampaui batas alamat fisik uint64/,
  'reservation arithmetic overflow must be rejected',
);

console.log('Phase 619: PMM reservation subtraction oracle regressions passed.');
