/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 52 — Pengujian keamanan rentang memori pengguna.
 */
import assert from 'node:assert/strict';
import { UserPointerSecurity, UserSecurityError } from '../../src/runtime/os/security/user-pointer.js';
import { AddressSpace } from '../../src/runtime/os/memory/address-space.js';
import { PagePermissions } from '../../src/runtime/os/memory/types.js';
import { PhysicalMemoryManager } from '../../src/runtime/os/memory/physical-memory.js';
import { VirtualMemoryManager } from '../../src/runtime/os/memory/virtual-memory.js';
import { SyscallDispatcher } from '../../src/runtime/os/syscall/syscall-dispatcher.js';
import { SyscallTable } from '../../src/runtime/os/syscall/syscall-table.js';
import { SyscallNumber } from '../../src/runtime/os/syscall/syscall-numbers.js';


let passed = 0;
let failed = 0;
function test(name: string, run: () => void): void {
  try { run(); passed++; console.log('[LULUS] ' + name); }
  catch (error) { failed++; console.error('[GAGAL] ' + name + ': ' + (error instanceof Error ? error.message : String(error))); }
}

console.log('=== NUSANTARA PHASE 52: KEAMANAN MEMORI PENGGUNA ===');

async function asyncTest(name: string, run: () => Promise<void>): Promise<void> {
  try { await run(); passed++; console.log('[LULUS] ' + name); }
  catch (error) { failed++; console.error('[GAGAL] ' + name + ': ' + (error instanceof Error ? error.message : String(error))); }
}

async function runAsyncDispatcherTests(): Promise<void> {


test('52.1 menolak panjang NaN', () => {
  const r = UserPointerSecurity.validateUserBuffer(0x10000n, Number.NaN);
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.BUFFER_OVERFLOW);
});
test('52.2 menolak panjang Infinity', () => {
  const r = UserPointerSecurity.validateUserBuffer(0x10000n, Number.POSITIVE_INFINITY);
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.BUFFER_OVERFLOW);
});
test('52.3 menolak panjang pecahan', () => {
  const r = UserPointerSecurity.validateUserBuffer(0x10000n, 1.5);
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.BUFFER_OVERFLOW);
});
test('52.4 menolak integer di luar rentang aman', () => {
  const r = UserPointerSecurity.validateUserBuffer(0x10000n, Number.MAX_SAFE_INTEGER + 1);
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.BUFFER_OVERFLOW);
});
test('52.5 menolak panjang negatif', () => {
  const r = UserPointerSecurity.validateUserBuffer(0x10000n, -1);
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.BUFFER_OVERFLOW);
});
test('52.6 tetap menerima rentang kecil yang valid', () => {
  const r = UserPointerSecurity.validateUserBuffer(0x10000n, 16);
  assert.equal(r.valid, true);
});
test('52.7 menolak ukuran string NaN tanpa memanggil pembaca memori', () => {
  let reads = 0;
  const r = UserPointerSecurity.validateUserString(0x10000n, Number.NaN, undefined, () => { reads++; return new Uint8Array(); });
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.BUFFER_OVERFLOW);
  assert.equal(reads, 0);
});
test('52.8 menolak ukuran string di atas batas 4 KiB', () => {
  const r = UserPointerSecurity.validateUserString(0x10000n, 4097);
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.BUFFER_TOO_LARGE);
});
test('52.9 copy_from_user menolak buffer kernel tujuan terlalu kecil', () => {
  const ok = UserPointerSecurity.copyFromUser(new Uint8Array(2), 0x10000n, 4, undefined, () => new Uint8Array([1,2,3,4]));
  assert.equal(ok, false);
});
test('52.10 copy_to_user menolak sumber kernel lebih kecil dari panjang yang diminta', () => {
  const ok = UserPointerSecurity.copyToUser(0x10000n, new Uint8Array([1,2]), 4, undefined, () => true);
  assert.equal(ok, false);
});

test('52.11 copy_from_user gagal tertutup jika reader belum dipasang', () => {
  const ok = UserPointerSecurity.copyFromUser(new Uint8Array(4), 0x10000n, 4);
  assert.equal(ok, false);
});
test('52.12 copy_to_user gagal tertutup jika writer belum dipasang', () => {
  const ok = UserPointerSecurity.copyToUser(0x10000n, new Uint8Array([1,2,3,4]), 4);
  assert.equal(ok, false);
});

test('52.13 string gagal tertutup jika reader belum dipasang', () => {
  const r = UserPointerSecurity.validateUserString(0x10000n, 16);
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.UNMAPPED_MEMORY);
});

test('52.14 string menolak hasil pembacaan yang lebih pendek dari batas', () => {
  const r = UserPointerSecurity.validateUserString(0x10000n, 4, undefined, () => new Uint8Array([65, 0]));
  assert.equal(r.valid, false);
  assert.equal(r.error, UserSecurityError.UNMAPPED_MEMORY);
});

test('52.15 string menerima data yang benar-benar dibaca dan null-terminated', () => {
  const r = UserPointerSecurity.validateUserString(0x10000n, 4, undefined, () => new Uint8Array([65, 66, 0, 0]));
  assert.equal(r.valid, true);
  assert.equal(r.length, 2);
  assert.equal(r.str, 'AB');
  assert.equal(r.error, UserSecurityError.OK);
});

test('52.16 address space menolak READ pada halaman tanpa izin baca', () => {
  const space = new AddressSpace();
  space.mapPage(0x0040_0000n, 0x0100_0000n, PagePermissions.NONE, true);
  const result = space.checkAccess(0x0040_0000n, 'READ', true);
  assert.equal(result.allowed, false);
  assert.equal(result.faultReason, 'READ_PROTECTION_VIOLATION');
});

test('52.17 address space tetap mengizinkan READ pada halaman READ-only', () => {
  const space = new AddressSpace();
  space.mapPage(0x0040_0000n, 0x0100_0000n, PagePermissions.READ, true);
  const result = space.checkAccess(0x0040_0000n, 'READ', true);
  assert.equal(result.allowed, true);
});

test('52.44 validasi pointer mengembalikan galat khusus saat halaman tidak dapat dibaca', () => {
  const space = new AddressSpace();
  space.mapPage(0x0041_0000n, 0x0101_0000n, PagePermissions.WRITE, true);
  const result = UserPointerSecurity.validateUserAddress(0x0041_0000n, false, space);
  assert.equal(result.valid, false);
  assert.equal(result.error, UserSecurityError.READ_PROTECTION_VIOLATION);
});

test('52.45 validasi buffer lintas tiga halaman mendeteksi halaman tengah yang tidak dapat dibaca', () => {
  const space = new AddressSpace();
  space.mapPage(0x0042_0000n, 0x0102_0000n, PagePermissions.READ, true);
  space.mapPage(0x0042_1000n, 0x0102_1000n, PagePermissions.WRITE, true);
  space.mapPage(0x0042_2000n, 0x0102_2000n, PagePermissions.READ, true);
  // Mulai pada dua byte terakhir halaman pertama dan berakhir pada halaman ketiga.
  // Panjang 0x1004 menjangkau tepat tiga halaman: 0x420000, 0x421000, 0x422000.
  const result = UserPointerSecurity.validateUserBuffer(0x0042_0FFEn, 0x1004, false, space);
  assert.equal(result.valid, false);
  assert.equal(result.error, UserSecurityError.READ_PROTECTION_VIOLATION);
});

test('52.49 buffer yang berakhir pada halaman yang tidak dipetakan ditolak sebagai UNMAPPED_MEMORY', () => {
  const space = new AddressSpace();
  space.mapPage(0x0043_0000n, 0x0103_0000n, PagePermissions.READ, true);
  space.mapPage(0x0043_1000n, 0x0103_1000n, PagePermissions.READ, true);
  // Rentang ini mencapai halaman 0x00432000 yang sengaja tidak dipetakan.
  const result = UserPointerSecurity.validateUserBuffer(0x0043_0FFEn, 0x2004, false, space);
  assert.equal(result.valid, false);
  assert.equal(result.error, UserSecurityError.UNMAPPED_MEMORY);
});

test('52.36 VMM tidak membebaskan frame eksternal saat unmapPage', () => {
  const pmm = new PhysicalMemoryManager(4 * 4096);
  const frame = pmm.allocateFrame();
  assert.ok(frame !== null);
  const freeBefore = pmm.getFreeFrameCount();
  const vmm = new VirtualMemoryManager(pmm, 0x200000n);
  vmm.mapPage(0x10000n, frame!);
  assert.equal(vmm.unmapPage(0x10000n), true);
  assert.equal(pmm.getFreeFrameCount(), freeBefore);
  assert.equal(pmm.freeFrame(frame!), true);
});

test('52.37 VMM clear membebaskan frame miliknya tetapi bukan frame eksternal', () => {
  const pmm = new PhysicalMemoryManager(8 * 4096);
  const externalFrame = pmm.allocateFrame();
  assert.ok(externalFrame !== null);
  const vmm = new VirtualMemoryManager(pmm, 0x200000n);
  vmm.mapPage(0x20000n, externalFrame!);
  const ownedFrame = vmm.allocateAndMap(0x30000n);
  assert.ok(ownedFrame !== null);
  const beforeClear = pmm.getFreeFrameCount();
  vmm.clear();
  assert.equal(pmm.getFreeFrameCount(), beforeClear + 1);
  assert.equal(pmm.freeFrame(externalFrame!), true);
});

test('52.38 AddressSpace destroy tidak membebaskan frame eksternal yang dipetakan', () => {
  const pmm = new PhysicalMemoryManager(8 * 4096);
  const externalFrame = pmm.allocateFrame();
  assert.ok(externalFrame !== null);
  const space = new AddressSpace(pmm);
  space.mapPage(0x0040_0000n, externalFrame!, PagePermissions.USER_READ_WRITE, true);
  const freeBeforeDestroy = pmm.getFreeFrameCount();
  space.destroy();
  assert.equal(pmm.getFreeFrameCount(), freeBeforeDestroy);
  assert.equal(pmm.freeFrame(externalFrame!), true);
});

test('52.39 AddressSpace destroy membebaskan frame yang dialokasikan oleh AddressSpace', () => {
  const pmm = new PhysicalMemoryManager(8 * 4096);
  const space = new AddressSpace(pmm);
  const frame = space.allocateAndMapUserPage(0x0050_0000n);
  assert.ok(frame !== null);
  const freeBeforeDestroy = pmm.getFreeFrameCount();
  space.destroy();
  assert.equal(pmm.getFreeFrameCount(), freeBeforeDestroy + 1);
});

test('52.40 VMM melepaskan frame milik lama saat mapping diganti frame eksternal', () => {
  const pmm = new PhysicalMemoryManager(8 * 4096);
  const vmm = new VirtualMemoryManager(pmm, 0x200000n);
  const ownedFrame = vmm.allocateAndMap(0x40000n);
  const externalFrame = pmm.allocateFrame();
  assert.ok(ownedFrame !== null && externalFrame !== null);
  const beforeReplace = pmm.getFreeFrameCount();
  vmm.mapPage(0x40000n, externalFrame!);
  assert.equal(pmm.getFreeFrameCount(), beforeReplace + 1);
  const beforeUnmap = pmm.getFreeFrameCount();
  vmm.unmapPage(0x40000n);
  assert.equal(pmm.getFreeFrameCount(), beforeUnmap);
  assert.equal(pmm.freeFrame(externalFrame!), true);
});

test('52.41 VMM mendukung transfer kepemilikan melalui unmapPage(false)', () => {
  const pmm = new PhysicalMemoryManager(4 * 4096);
  const vmm = new VirtualMemoryManager(pmm, 0x200000n);
  const frame = vmm.allocateAndMap(0x50000n);
  assert.ok(frame !== null);
  assert.equal(vmm.unmapPage(0x50000n, false), true);
  assert.equal(pmm.freeFrame(frame!), true);
});

test('52.42 AddressSpace melepaskan frame milik lama saat mapping diganti frame eksternal', () => {
  const pmm = new PhysicalMemoryManager(8 * 4096);
  const space = new AddressSpace(pmm);
  const ownedFrame = space.allocateAndMapUserPage(0x0060_0000n);
  const externalFrame = pmm.allocateFrame();
  assert.ok(ownedFrame !== null && externalFrame !== null);
  const beforeReplace = pmm.getFreeFrameCount();
  space.mapPage(0x0060_0000n, externalFrame!, PagePermissions.USER_READ_WRITE, true);
  assert.equal(pmm.getFreeFrameCount(), beforeReplace + 1);
  const beforeUnmap = pmm.getFreeFrameCount();
  space.unmapPage(0x0060_0000n);
  assert.equal(pmm.getFreeFrameCount(), beforeUnmap);
  assert.equal(pmm.freeFrame(externalFrame!), true);
});

test('52.43 AddressSpace mendukung transfer kepemilikan melalui unmapPage(false)', () => {
  const pmm = new PhysicalMemoryManager(4 * 4096);
  const space = new AddressSpace(pmm);
  const frame = space.allocateAndMapUserPage(0x0070_0000n);
  assert.ok(frame !== null);
  assert.equal(space.unmapPage(0x0070_0000n, false), true);
  assert.equal(pmm.freeFrame(frame!), true);
});




await asyncTest('52.18 dispatcher memberikan copy_from_user ke handler dengan data kernel hasil salin lintas halaman', async () => {
  const space = new AddressSpace();
  space.mapPage(0x0050_0000n, 0x0110_0000n, PagePermissions.USER_READ_WRITE, true);
  space.mapPage(0x0050_1000n, 0x0110_1000n, PagePermissions.USER_READ_WRITE, true);
  const table = new SyscallTable();
  let received = '';
  table.register({
    number: 9001, name: 'test_copy_from_user', minArgs: 2,
    handler: (args, ctx) => {
      const bytes = ctx.userMemory?.copyFromUser(args[0], Number(args[1]));
      received = bytes ? new TextDecoder().decode(bytes) : '';
      return BigInt(bytes?.length ?? -1);
    },
  });
  const dispatcher = new SyscallDispatcher(table);
  dispatcher.setMemoryAccessors(
    (_space, _address, length) => new TextEncoder().encode('ABCD').subarray(0, length),
    () => true,
  );
  const result = await dispatcher.dispatch(9001, [0x0050_0FFEn, 4n], {
    callingProcessId: 7, callingThreadId: 1, isKernelCaller: false, addressSpace: space,
  });
  assert.equal(result, 4n);
  assert.equal(received, 'ABCD');
});

await asyncTest('52.19 copy_from_user handler gagal tertutup jika reader tidak dipasang', async () => {
  const table = new SyscallTable();
  table.register({
    number: 9002, name: 'test_copy_from_user_without_reader', minArgs: 2,
    handler: (args, ctx) => BigInt(ctx.userMemory?.copyFromUser(args[0], Number(args[1]))?.length ?? -1),
  });
  const dispatcher = new SyscallDispatcher(table);
  const space = new AddressSpace();
  space.mapPage(0x0060_0000n, 0x0120_0000n, PagePermissions.USER_READ_WRITE, true);
  const result = await dispatcher.dispatch(9002, [0x0060_0000n, 4n], {
    callingProcessId: 7, callingThreadId: 1, isKernelCaller: false, addressSpace: space,
  });
  assert.equal(result, -1n);
});

await asyncTest('52.20 copy_to_user handler menulis hanya melalui writer yang dipasang', async () => {
  const table = new SyscallTable();
  let written = '';
  table.register({
    number: 9003, name: 'test_copy_to_user', minArgs: 1,
    handler: (_args, ctx) => BigInt(ctx.userMemory?.copyToUser(0x0070_0000n, new TextEncoder().encode('OK')) ? 1 : 0),
  });
  const dispatcher = new SyscallDispatcher(table);
  dispatcher.setMemoryAccessors(
    () => null,
    (_space, _address, data) => { written = new TextDecoder().decode(data); return true; },
  );
  const space = new AddressSpace();
  space.mapPage(0x0070_0000n, 0x0130_0000n, PagePermissions.USER_READ_WRITE, true);
  const result = await dispatcher.dispatch(9003, [0n], {
    callingProcessId: 7, callingThreadId: 1, isKernelCaller: false, addressSpace: space,
  });
  assert.equal(result, 1n);
  assert.equal(written, 'OK');
});


await asyncTest('52.21 syscall pointer ditolak jika konteks proses tidak membawa address space', async () => {
  const dispatcher = new SyscallDispatcher(new SyscallTable());
  dispatcher.setMemoryAccessors(
    (_space, _address, length) => new Uint8Array(length),
    () => true,
  );
  const result = await dispatcher.dispatch(SyscallNumber.CONSOLE_WRITE, [0x0080_0000n, 4n], {
    callingProcessId: 7, callingThreadId: 1, isKernelCaller: false,
  });
  assert.equal(result, -14n);
});



}


await asyncTest('52.46 dispatcher menolak hasil syscall di atas signed 64-bit', async () => {
  const table = new SyscallTable();
  table.register({ number: 9008, name: 'test_positive_return_overflow', minArgs: 0, handler: () => 1n << 63n });
  const dispatcher = new SyscallDispatcher(table);
  const registers = {
    rax: 9008n, rbx: 0n, rcx: 0n, rdx: 0n, rsi: 0n, rdi: 0n, rbp: 0n, rsp: 0n,
    r8: 0n, r9: 0n, r10: 0n, r11: 0n, r12: 0n, r13: 0n, r14: 0n, r15: 0n,
    rip: 0n, rflags: 0n, cs: 0x23, ss: 0x1b,
  };
  assert.equal(await dispatcher.dispatchFromRegisters(registers, {
    callingProcessId: 1, callingThreadId: 1, isKernelCaller: false,
  }), -22n);
  assert.equal(registers.rax, -22n);
});

await asyncTest('52.47 dispatcher menolak hasil syscall di bawah signed 64-bit', async () => {
  const table = new SyscallTable();
  table.register({ number: 9009, name: 'test_negative_return_overflow', minArgs: 0, handler: () => -(1n << 63n) - 1n });
  const dispatcher = new SyscallDispatcher(table);
  const registers = {
    rax: 9009n, rbx: 0n, rcx: 0n, rdx: 0n, rsi: 0n, rdi: 0n, rbp: 0n, rsp: 0n,
    r8: 0n, r9: 0n, r10: 0n, r11: 0n, r12: 0n, r13: 0n, r14: 0n, r15: 0n,
    rip: 0n, rflags: 0n, cs: 0x23, ss: 0x1b,
  };
  assert.equal(await dispatcher.dispatchFromRegisters(registers, {
    callingProcessId: 1, callingThreadId: 1, isKernelCaller: false,
  }), -22n);
  assert.equal(registers.rax, -22n);
});

await asyncTest('52.48 dispatcher mempertahankan batas minimum dan maksimum signed 64-bit', async () => {
  const table = new SyscallTable();
  table.register({ number: 9010, name: 'test_signed_return_boundaries', minArgs: 0, handler: (args) => args[0] });
  const dispatcher = new SyscallDispatcher(table);
  const registers = (rax: bigint, rdi: bigint) => ({
    rax, rbx: 0n, rcx: 0n, rdx: 0n, rsi: 0n, rdi, rbp: 0n, rsp: 0n,
    r8: 0n, r9: 0n, r10: 0n, r11: 0n, r12: 0n, r13: 0n, r14: 0n, r15: 0n,
    rip: 0n, rflags: 0n, cs: 0x23, ss: 0x1b,
  });
  const ctx = { callingProcessId: 1, callingThreadId: 1, isKernelCaller: false };
  const max = (1n << 63n) - 1n;
  const min = -(1n << 63n);
  const maxRegs = registers(9010n, max);
  const minRegs = registers(9010n, min);
  assert.equal(await dispatcher.dispatchFromRegisters(maxRegs, ctx), max);
  assert.equal(maxRegs.rax, max);
  assert.equal(await dispatcher.dispatchFromRegisters(minRegs, ctx), min);
  assert.equal(minRegs.rax, min);
});

void runAsyncDispatcherTests().then(() => {
console.log('Phase 52: LULUS=' + passed + ', GAGAL=' + failed + ', TOTAL=' + (passed + failed));
if (failed > 0) process.exitCode = 1;
});
