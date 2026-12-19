/** @license SPDX-License-Identifier: Apache-2.0
 * PHASE 90 — Native x86-64 PMM allocate/free API contract.
 */
import assert from 'node:assert/strict';
import {
  X86BootstrapEncoder,
  X86_BOOTSTRAP_PMM_ALLOCATED_BITMAP_BASE,
  X86_BOOTSTRAP_PMM_ALLOCATED_BITMAP_BYTES,
  X86_BOOTSTRAP_PMM_API_TEST_FRAME_ADDRESS,
  X86_BOOTSTRAP_PMM_BITMAP_BASE,
  X86_BOOTSTRAP_PMM_BITMAP_FREE_COUNT_ADDRESS,
  X86_BOOTSTRAP_PMM_BITMAP_LIMIT_BYTES,
  X86_BOOTSTRAP_PMM_BITMAP_MANAGED_FRAMES,
  X86_BOOTSTRAP_FIXED_RESERVATIONS,
} from '../../src/compiler/targets/kernel/x86-bootstrap-encoder.js';
import { BOOTSTRAP_PHYSICAL_MEMORY_RESERVATIONS } from '../../src/runtime/os/boot/multiboot2-memory-regions.js';

assert.equal(X86_BOOTSTRAP_PMM_ALLOCATED_BITMAP_BASE, 0x27a100);
assert.equal(X86_BOOTSTRAP_PMM_ALLOCATED_BITMAP_BYTES, 0x800);
assert.equal(X86_BOOTSTRAP_PMM_API_TEST_FRAME_ADDRESS, 0x27a000);
assert.equal(X86_BOOTSTRAP_PMM_BITMAP_MANAGED_FRAMES, 0x4000);
assert.equal(X86_BOOTSTRAP_PMM_BITMAP_LIMIT_BYTES, 0x04000000);
assert.ok(X86_BOOTSTRAP_FIXED_RESERVATIONS.some(r => r.start === 0x27a000 && r.end === 0x27b000));
assert.ok(BOOTSTRAP_PHYSICAL_MEMORY_RESERVATIONS.some(r => r.base === 0x27a000n && r.length === 0x1000n));
for (let i = 1; i < X86_BOOTSTRAP_FIXED_RESERVATIONS.length; i++) {
  assert.ok(X86_BOOTSTRAP_FIXED_RESERVATIONS[i - 1].end <= X86_BOOTSTRAP_FIXED_RESERVATIONS[i].start,
    'fixed reservations remain sorted and disjoint');
}

const binary = X86BootstrapEncoder.generateBootstrapBinary();
const code = Array.from(binary.codeBytes);
assert.ok(binary.pmmAllocateFrameAddress > binary.entryPoint, 'allocator is exposed as a callable kernel entrypoint');
assert.ok(binary.pmmFreeFrameAddress > binary.pmmAllocateFrameAddress, 'free routine is exposed after allocate routine');
assert.ok(Number(binary.pmmFreeFrameAddress - binary.entryPoint) < code.length, 'native PMM entrypoints point inside emitted kernel code');
const allocateOffset = Number(binary.pmmAllocateFrameAddress - binary.entryPoint);
const freeOffset = Number(binary.pmmFreeFrameAddress - binary.entryPoint);
assert.deepEqual(code.slice(allocateOffset, allocateOffset + 5),
  [0x9c, 0x50, 0x51, 0x52, 0x56],
  'allocator diagnostics save flags and caller-visible registers before serial output');
assert.deepEqual(code.slice(allocateOffset + 5, allocateOffset + 8), [0x48, 0x8d, 0x35],
  'allocator diagnostics load the serial message address after saving caller state');
assert.equal(code[allocateOffset + 12], 0xe8,
  'allocator diagnostics call the serial printer');
assert.deepEqual(code.slice(allocateOffset + 17, allocateOffset + 22),
  [0x5e, 0x5a, 0x59, 0x58, 0x9d],
  'allocator diagnostics restore caller-visible registers and flags after serial output');
assert.deepEqual(code.slice(allocateOffset + 22, allocateOffset + 26), [0x53, 0x57, 0x31, 0xc0],
  'allocate entrypoint then starts its documented callee-save prologue and frame scan');
for (const reservation of X86_BOOTSTRAP_FIXED_RESERVATIONS) {
  const startFrame = Math.ceil(reservation.start / 0x1000);
  const endFrame = Math.ceil(reservation.end / 0x1000);
  for (const frame of [startFrame, endFrame]) {
    const immediate = [0x3d, frame & 0xff, (frame >>> 8) & 0xff,
      (frame >>> 16) & 0xff, (frame >>> 24) & 0xff];
    assert.ok(code.some((_, offset) => immediate.every((value, index) => code[offset + index] === value)),
      `allocator guards fixed reservation boundary frame ${frame.toString(16)}`);
  }
}
const freeCode = code.slice(freeOffset, freeOffset + 2048);
for (const reservation of X86_BOOTSTRAP_FIXED_RESERVATIONS) {
  for (const address of [reservation.start, reservation.end]) {
    const immediate = [0x81, 0xff, address & 0xff, (address >>> 8) & 0xff,
      (address >>> 16) & 0xff, (address >>> 24) & 0xff];
    assert.ok(freeCode.some((_, offset) => immediate.every((value, index) => freeCode[offset + index] === value)),
      `free rejects fixed reservation boundary 0x${address.toString(16)}`);
  }
}
assert.deepEqual(code.slice(freeOffset, freeOffset + 3), [0x48, 0x81, 0xff],
  'free entrypoint begins by validating the 64-bit physical address');
const has = (bytes: number[]) => code.some((_, i) => bytes.every((v, j) => code[i + j] === v));
const marker = new TextEncoder().encode('NUSANTARA_PMM_NATIVE_ALLOC_FREE_OK');
const reservedFreeMarker = new TextEncoder().encode('NUSANTARA_PMM_RESERVED_FREE_REJECTED_OK');
assert.ok(code.some((_, i) => reservedFreeMarker.every((v, j) => code[i + j] === v)),
  'boot self-test rejects freeing a reserved page and preserves both bitmap bits');
assert.ok(code.some((_, i) => [0x0f, 0xa3, 0x0f].every((v, j) => code[i + j] === v)),
  'boot self-test reads back the reserved page ownership/free bitmap bits');

assert.ok(code.some((_, i) => marker.every((v, j) => code[i + j] === v)), 'native PMM self-test marker is embedded');
assert.ok(has([0xf0, 0x0f, 0xab, 0x0f]), 'allocation atomically claims a free frame bit');
assert.ok(has([0xf0, 0x0f, 0xb3, 0x0f]), 'free atomically clears allocation ownership and free-state bits');
assert.ok(has([0xf7, 0xc7, 0xff, 0x0f, 0x00, 0x00]), 'free rejects any non-page-aligned address');
assert.ok(has([0xf0, 0xff, 0x0c, 0x25]), 'allocation decrements free-frame counter atomically');
assert.ok(has([0xf0, 0xff, 0x04, 0x25]), 'free increments free-frame counter atomically');
for (const address of [X86_BOOTSTRAP_PMM_ALLOCATED_BITMAP_BASE, X86_BOOTSTRAP_PMM_BITMAP_BASE, X86_BOOTSTRAP_PMM_BITMAP_FREE_COUNT_ADDRESS]) {
  const bytes = [address & 0xff, (address >>> 8) & 0xff, (address >>> 16) & 0xff, (address >>> 24) & 0xff];
  assert.ok(has(bytes), `native allocator references physical metadata address 0x${address.toString(16)}`);
}
console.log('Phase 90: native PMM allocate/free bytecode and reservation contract passed.');
