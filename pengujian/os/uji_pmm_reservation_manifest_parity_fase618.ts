/** @license SPDX-License-Identifier: Apache-2.0
 * PHASE 618 — PMM fixed-reservation manifest parity.
 *
 * The native x86 bootstrap encoder and the TypeScript boot-memory model must
 * describe the same physical exclusions. This is a static contract test; it
 * does not claim that firmware memory maps or physical hardware were tested.
 */
import assert from 'node:assert/strict';
import {
  X86_BOOTSTRAP_FIXED_RESERVATIONS,
  X86_BOOTSTRAP_PMM_BITMAP_LIMIT_BYTES,
  X86_BOOTSTRAP_PMM_BITMAP_PAGE_SIZE,
} from '../../src/compiler/targets/kernel/x86-bootstrap-encoder.js';
import {
  BOOTSTRAP_MINIMUM_ALLOCATABLE_ADDRESS,
  BOOTSTRAP_PHYSICAL_MEMORY_RESERVATIONS,
} from '../../src/runtime/os/boot/multiboot2-memory-regions.js';

const pageSize = X86_BOOTSTRAP_PMM_BITMAP_PAGE_SIZE;
const managedLimit = X86_BOOTSTRAP_PMM_BITMAP_LIMIT_BYTES;
assert.equal(pageSize, 0x1000, 'native PMM page size must remain 4 KiB');
assert.equal(managedLimit, 0x04000000, 'native PMM managed window must remain 64 MiB');
assert.equal(BOOTSTRAP_MINIMUM_ALLOCATABLE_ADDRESS, 0x200000n,
  'runtime model must exclude the low bootstrap/kernel area');

for (let i = 0; i < X86_BOOTSTRAP_FIXED_RESERVATIONS.length; i++) {
  const current = X86_BOOTSTRAP_FIXED_RESERVATIONS[i];
  assert.ok(Number.isSafeInteger(current.start) && Number.isSafeInteger(current.end),
    `fixed reservation #${i} must use safe integer bounds`);
  assert.ok(current.start >= 0 && current.start < current.end,
    `fixed reservation #${i} must be a non-empty half-open interval`);
  assert.equal(current.start % pageSize, 0,
    `fixed reservation #${i} start must be page-aligned`);
  assert.equal(current.end % pageSize, 0,
    `fixed reservation #${i} end must be page-aligned`);
  assert.ok(current.end <= managedLimit,
    `fixed reservation #${i} must fit the native PMM managed window`);
  if (i > 0) {
    const previous = X86_BOOTSTRAP_FIXED_RESERVATIONS[i - 1];
    assert.ok(previous.start < current.start, 'fixed reservations must be strictly sorted');
    assert.ok(previous.end <= current.start, 'fixed reservations must not overlap');
  }
}

const runtime = BOOTSTRAP_PHYSICAL_MEMORY_RESERVATIONS
  .map(r => ({ start: r.base, end: r.base + r.length }))
  .sort((a, b) => a.start < b.start ? -1 : a.start > b.start ? 1 : 0);

// Every native fixed exclusion at/above the allocatable floor must be covered
// completely by one or more runtime-model reservations. Adjacent runtime
// entries may jointly cover a native interval.
for (const fixed of X86_BOOTSTRAP_FIXED_RESERVATIONS) {
  if (fixed.end <= Number(BOOTSTRAP_MINIMUM_ALLOCATABLE_ADDRESS)) continue;
  let cursor = BigInt(fixed.start);
  const end = BigInt(fixed.end);
  for (const range of runtime) {
    if (range.end <= cursor) continue;
    if (range.start > cursor) break;
    if (range.end > cursor) cursor = range.end;
    if (cursor >= end) break;
  }
  assert.ok(cursor >= end,
    `runtime reservation manifest does not fully cover native fixed interval [0x${fixed.start.toString(16)}, 0x${fixed.end.toString(16)})`);
}

console.log('Phase 618: native/runtime PMM reservation manifest parity passed.');
