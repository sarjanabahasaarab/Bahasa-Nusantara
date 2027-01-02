/**
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 781 — Hardware SYSCALL FMASK policy regression.
 * Structural machine-code check; QEMU remains the execution gate.
 */
import assert from 'node:assert/strict';
import { X86BootstrapEncoder } from '../../src/compiler/targets/kernel/x86-bootstrap-encoder.js';

const code = X86BootstrapEncoder.generateBootstrapBinary().codeBytes;
function findBytes(needle: readonly number[]): number {
  outer: for (let i = 0; i <= code.length - needle.length; i++) {
    for (let j = 0; j < needle.length; j++) {
      if (code[i + j] !== needle[j]) continue outer;
    }
    return i;
  }
  return -1;
}

// IA32_FMASK = 0x00077700: clear TF, IF, DF, IOPL, NT, RF, VM and AC.
const fmaskWrite = findBytes([
  0xb9, 0x84, 0x00, 0x00, 0xc0,
  0xb8, 0x00, 0x77, 0x07, 0x00,
  0x31, 0xd2, 0x0f, 0x30
]);
assert.ok(fmaskWrite >= 0, 'bootstrap must clear unsafe flags before entering kernel code');
assert.ok(findBytes([0x0f, 0x01, 0xf8, 0xfc]) >= 0,
  'syscall entry must SWAPGS then CLD before running kernel code');
console.log('PHASE781_SYSCALL_FMASK_POLICY_OK');
console.log('Structural bytecode contract only; QEMU execution remains required.');
