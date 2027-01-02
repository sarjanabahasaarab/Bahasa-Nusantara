/**
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 834 — Bootstrap syscall entry/return preservation contract.
 * Structural generated-bytecode test; QEMU execution remains mandatory.
 */
import assert from 'node:assert/strict';
import { X86BootstrapEncoder } from '../../src/compiler/targets/kernel/x86-bootstrap-encoder.js';

const code = X86BootstrapEncoder.generateBootstrapBinary().codeBytes;
function findBytes(needle: readonly number[], from = 0): number {
  outer: for (let i = from; i <= code.length - needle.length; i++) {
    for (let j = 0; j < needle.length; j++) {
      if (code[i + j] !== needle[j]) continue outer;
    }
    return i;
  }
  return -1;
}

// SYSCALL entry must exchange GS, save user RSP, then select the kernel stack.
const swapGsClD = findBytes([0x0f, 0x01, 0xf8, 0xfc]);
const saveUserRsp = findBytes([0x65, 0x48, 0x89, 0x24, 0x25, 0x08, 0, 0, 0], swapGsClD);
const loadKernelRsp = findBytes([0x65, 0x48, 0x8b, 0x24, 0x25, 0, 0, 0, 0], saveUserRsp);
assert.ok(swapGsClD >= 0, 'entry must SWAPGS and clear DF');
assert.ok(saveUserRsp > swapGsClD, 'entry must save user RSP before replacing it');
assert.ok(loadKernelRsp > saveUserRsp, 'entry must switch to the kernel syscall stack');

// The bootstrap frame is [RDX, RBX, R11, RCX] at offsets 0, 8, 16, 24.
const framePushes = findBytes([0x51, 0x41, 0x53, 0x53, 0x52], loadKernelRsp);
assert.ok(framePushes > loadKernelRsp, 'entry must save RCX/R11/RBX/RDX in the documented order');
const savedRipRead = findBytes([0x48, 0x8b, 0x5c, 0x24, 0x18], framePushes);
assert.ok(savedRipRead > framePushes, 'return path must read saved RIP from frame offset +24');

// Restore the saved general registers and user stack before restoring user GS/SYSRETQ.
const restore = findBytes([0x5a, 0x5b, 0x41, 0x5b, 0x59], savedRipRead);
const restoreUserRsp = findBytes([0x65, 0x48, 0x8b, 0x24, 0x25, 0x08, 0, 0, 0], restore);
const restoreGs = findBytes([0x0f, 0x01, 0xf8], restoreUserRsp);
const sysret = findBytes([0x48, 0x0f, 0x07], restoreGs);
assert.ok(restore > savedRipRead, 'return path must restore RDX/RBX/R11/RCX');
assert.ok(restoreUserRsp > restore, 'return path must restore saved user RSP');
assert.ok(restoreGs > restoreUserRsp, 'return path must SWAPGS back before SYSRETQ');
assert.ok(sysret > restoreGs, 'SYSRETQ must occur after register and GS restoration');

console.log('PHASE834_SYSCALL_ENTRY_PRESERVATION_OK');
console.log('Structural bytecode contract only; QEMU execution remains required.');
