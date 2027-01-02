/**
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 782 — SYSRET user RFLAGS sanitization regression.
 * Structural generated-bytecode test; QEMU remains the execution gate.
 */
import assert from 'node:assert/strict';
import { X86BootstrapEncoder } from '../../src/compiler/targets/kernel/x86-bootstrap-encoder.js';
const code = X86BootstrapEncoder.generateBootstrapBinary().codeBytes;
function findBytes(needle: readonly number[]): number {
  outer: for (let i=0;i<=code.length-needle.length;i++) {
    for(let j=0;j<needle.length;j++) if(code[i+j]!==needle[j]) continue outer;
    return i;
  }
  return -1;
}
// ~0x77500 = clear TF, DF, IOPL, NT, RF, VM, AC; preserve IF.
const mask = findBytes([0x48,0x81,0x64,0x24,0x10,0xff,0x8a,0xf8,0xff]);
const reservedOne = findBytes([0x48,0x83,0x4c,0x24,0x10,0x02]);
const sysret = findBytes([0x48,0x0f,0x07]);
assert.ok(mask >= 0, 'SYSRET frame must clear unsafe RFLAGS including AC');
assert.ok(reservedOne > mask, 'reserved RFLAGS bit 1 must be set after sanitization');
assert.ok(sysret > reservedOne, 'sanitization must occur before SYSRETQ');
console.log('PHASE782_SYSRET_RFLAGS_SANITIZATION_OK');
console.log('Structural bytecode contract only; QEMU execution remains required.');
