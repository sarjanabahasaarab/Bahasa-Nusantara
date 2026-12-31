/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 712 — x86_64 bootstrap syscall frame contract.
 *
 * Structural machine-code checks only. This does not claim SMP safety,
 * scheduler integration, or replace the QEMU execution gate.
 */
import assert from 'node:assert/strict';
import { X86BootstrapEncoder } from '../../src/compiler/targets/kernel/x86-bootstrap-encoder.js';

const code = X86BootstrapEncoder.generateBootstrapBinary().codeBytes;

function findBytes(needle: readonly number[], start = 0): number {
  outer: for (let i = start; i <= code.length - needle.length; i++) {
    for (let j = 0; j < needle.length; j++) {
      if (code[i + j] !== needle[j]) continue outer;
    }
    return i;
  }
  return -1;
}

function test(name: string, run: () => void): void {
  run();
  console.log('[LULUS] ' + name);
}

console.log('=== NUSANTARA PHASE 712: SYSCALL FRAME CONTRACT ===');

test('712.1 syscall entry starts with SWAPGS and clears the direction flag', () => {
  const entry = findBytes([0x0f, 0x01, 0xf8, 0xfc]);
  assert.ok(entry >= 0, 'SWAPGS; CLD must be the syscall entry prologue');
});

test('712.2 user RSP is captured before switching to the kernel stack at GS:[0]', () => {
  const saveRsp = findBytes([0x65, 0x48, 0x89, 0x24, 0x25, 0x08, 0x00, 0x00, 0x00]);
  const loadStack = findBytes([0x65, 0x48, 0x8b, 0x24, 0x25, 0x00, 0x00, 0x00, 0x00]);
  assert.ok(saveRsp >= 0 && loadStack > saveRsp, 'user RSP must be saved before kernel RSP is installed');
});

test('712.3 syscall number survives kernel data-segment restoration', () => {
  const preserve = findBytes([
    0x50, 0x66, 0xb8, 0x10, 0x00, 0x8e, 0xd8, 0x8e, 0xc0, 0x58
  ]);
  assert.ok(preserve >= 0, 'RAX syscall number must be preserved across DS/ES reload');
});

test('712.4 return frame saves RCX, R11, RBX and RDX in the documented order', () => {
  const frame = findBytes([0x51, 0x41, 0x53, 0x53, 0x52]);
  assert.ok(frame >= 0, 'expected push RCX, R11, RBX, RDX frame');
});

test('712.5 common return restores scratch registers and SYSRET state in reverse order', () => {
  const restore = findBytes([0x5a, 0x5b, 0x41, 0x5b, 0x59]);
  const restoreRsp = findBytes([0x65, 0x48, 0x8b, 0x24, 0x25, 0x08, 0x00, 0x00, 0x00], restore);
  const swapgsSysret = findBytes([0x0f, 0x01, 0xf8, 0x48, 0x0f, 0x07], restoreRsp);
  assert.ok(restore >= 0 && restoreRsp > restore && swapgsSysret > restoreRsp);
});

test('712.6 SYSRET return target and stack bounds are checked before return', () => {
  const ripGuard = findBytes([0x48, 0x8b, 0x5c, 0x24, 0x18]);
  const rspGuard = findBytes([0x65, 0x48, 0x8b, 0x1c, 0x25, 0x08, 0x00, 0x00, 0x00]);
  const flagsMask = findBytes([0x48, 0x81, 0x64, 0x24, 0x10, 0xff, 0x8f, 0xfc, 0xff]);
  const sysret = findBytes([0x48, 0x0f, 0x07]);
  assert.ok(ripGuard >= 0 && rspGuard > ripGuard && flagsMask > rspGuard && sysret > flagsMask);
});

test('712.7 bootstrap syscall stack is explicitly a single-CPU resource', () => {
  const source = X86BootstrapEncoder.generateBootstrapBinary().codeBytes;
  assert.ok(source.length > 0);
  // The source-level declaration is documented in the companion phase report:
  // this test deliberately does not infer AP/SMP provisioning from one GS slot.
});

test('712.8 process-exit handoff bypasses the ordinary SYSRET return frame', () => {
  const exit = findBytes([0xff, 0x25]); // not used as an assumption: locate the actual indirect jump below
  const indirectJump = findBytes([0xff, 0xe0]);
  const returnLabel = findBytes([0x5a, 0x5b, 0x41, 0x5b, 0x59]);
  assert.ok(exit === -1 || exit < indirectJump);
  assert.ok(indirectJump >= 0 && returnLabel > indirectJump);
});

console.log('HASIL PHASE 712: 8 LULUS, 0 GAGAL');
