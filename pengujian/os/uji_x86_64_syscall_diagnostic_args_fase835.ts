/**
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 835 — Bootstrap syscall diagnostic argument preservation.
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

function assertDiagnosticPreservesArguments(from: number, label: string): number {
  // push rsi; push rdi; LEA RSI,[RIP+message]; CALL print_serial64;
  // pop rdi; pop rsi. Two pushes/pops preserve the call-site stack alignment.
  const save = findBytes([0x56, 0x57], from);
  assert.ok(save >= 0, label + ': must save RSI and RDI before diagnostic output');
  const messageAddress = findBytes([0x48, 0x8d, 0x35], save + 2);
  assert.ok(messageAddress > save, label + ': must prepare the diagnostic message after saving arguments');
  const call = findBytes([0xe8], messageAddress + 7);
  assert.ok(call > messageAddress, label + ': must call the serial diagnostic helper');
  const restore = findBytes([0x5f, 0x5e], call + 5);
  assert.ok(restore > call, label + ': must restore RDI and RSI after diagnostic output');
  return restore + 2;
}

// SYS_PROCESS_ID (2) and SYS_CONSOLE_WRITE (6) both emit diagnostics.
const pidCompare = findBytes([0x48, 0x83, 0xf8, 0x02]);
assert.ok(pidCompare >= 0, 'SYS_PROCESS_ID dispatch must exist');
const pidSave = findBytes([0x56, 0x57], pidCompare);
assert.ok(pidSave > pidCompare, 'SYS_PROCESS_ID must preserve argument registers');
const pidDone = assertDiagnosticPreservesArguments(pidSave, 'SYS_PROCESS_ID');

// Locate the first SYS_CONSOLE_WRITE buffer-bound check (mov rbx, 0x00400000).
const writeHandler = findBytes([0x48, 0xbb, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00], pidDone);
assert.ok(writeHandler > pidDone, 'SYS_CONSOLE_WRITE buffer guard must follow the PID handler');
const writeSave = findBytes([0x56, 0x57], writeHandler);
assert.ok(writeSave > writeLabel, 'SYS_CONSOLE_WRITE must preserve argument registers');
assertDiagnosticPreservesArguments(writeSave, 'SYS_CONSOLE_WRITE');

assert.ok(pidDone < writeSave, 'PID diagnostic sequence must precede console-write diagnostic sequence');

console.log('PHASE835_SYSCALL_DIAGNOSTIC_ARGUMENT_PRESERVATION_OK');
console.log('Structural bytecode contract only; QEMU execution remains required.');
