/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * PHASE 54 — Bootstrap CPU-local syscall stack via GS/SWAPGS.
 *
 * These checks validate generated x86-64 machine-code structure. QEMU boot
 * validation remains the execution-level gate; this is not an SMP/AP claim.
 */
import assert from 'node:assert/strict';
import { X86BootstrapEncoder } from '../../src/compiler/targets/kernel/x86-bootstrap-encoder.js';
import { Thread } from '../../src/runtime/os/process/thread.js';
import { GDT64Manager } from '../../src/runtime/os/hal/gdt-tss.js';
import { KernelScheduler } from '../../src/runtime/os/scheduler/kernel-scheduler.js';

const code = X86BootstrapEncoder.generateBootstrapBinary().codeBytes;

function containsBytes(needle: readonly number[]): boolean {
  outer: for (let i = 0; i <= code.length - needle.length; i++) {
    for (let j = 0; j < needle.length; j++) {
      if (code[i + j] !== needle[j]) continue outer;
    }
    return true;
  }
  return false;
}

function countBytes(needle: readonly number[]): number {
  let count = 0;
  for (let i = 0; i <= code.length - needle.length; i++) {
    if (needle.every((value, offset) => code[i + offset] === value)) count++;
  }
  return count;
}

function findBytes(needle: readonly number[]): number {
  outer: for (let i = 0; i <= code.length - needle.length; i++) {
    for (let j = 0; j < needle.length; j++) {
      if (code[i + j] !== needle[j]) continue outer;
    }
    return i;
  }
  return -1;
}

let passed = 0;
function test(name: string, run: () => void): void {
  run();
  passed++;
  console.log('[LULUS] ' + name);
}

console.log('=== NUSANTARA PHASE 54: CPU-LOCAL SYSCALL STACK ===');

test('54.1 kernel GS base and user KERNEL_GS_BASE are initialized through WRMSR', () => {
  assert.ok(containsBytes([0xb9, 0x01, 0x01, 0x00, 0xc0])); // IA32_GS_BASE
  assert.ok(containsBytes([0xb9, 0x02, 0x01, 0x00, 0xc0])); // IA32_KERNEL_GS_BASE
  assert.ok(containsBytes([0xb8, 0x00, 0x10, 0x25, 0x00])); // CPU-local area 0x251000
});

test('54.2 CPU-local syscall stack top is stored at GS:[0]', () => {
  assert.ok(containsBytes([0x65, 0x48, 0x89, 0x04, 0x25, 0x00, 0x00, 0x00, 0x00]));
});

test('54.3 syscall entry saves user RSP and switches to GS-local kernel stack', () => {
  assert.ok(containsBytes([0x65, 0x48, 0x89, 0x24, 0x25, 0x08, 0x00, 0x00, 0x00]));
  assert.ok(containsBytes([0x65, 0x48, 0x8b, 0x24, 0x25, 0x00, 0x00, 0x00, 0x00]));
});

test('54.4 syscall return restores user RSP before SWAPGS and SYSRETQ', () => {
  assert.ok(containsBytes([0x65, 0x48, 0x8b, 0x24, 0x25, 0x08, 0x00, 0x00, 0x00]));
  assert.ok(containsBytes([0x0f, 0x01, 0xf8, 0x48, 0x0f, 0x07]));
});

test('54.5 both Ring 3 entries and user-origin page fault switch GS correctly', () => {
  // Process A, Process B, syscall entry, syscall return, and user #PF recovery.
  assert.ok(countBytes([0x0f, 0x01, 0xf8]) >= 5);
});

test('54.6 common SYSRETQ path validates saved user RIP and RSP before returning', () => {
  const ripGuard = findBytes([0x48, 0x8b, 0x5c, 0x24, 0x18, 0x48, 0xba, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x48, 0x39, 0xd3]);
  const rspGuard = findBytes([0x65, 0x48, 0x8b, 0x1c, 0x25, 0x08, 0x00, 0x00, 0x00, 0x48, 0xba, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x48, 0x39, 0xd3]);
  const flagsMask = findBytes([0x48, 0x81, 0x64, 0x24, 0x10, 0xff, 0x8f, 0xfc, 0xff]);
  const sysret = findBytes([0x48, 0x0f, 0x07]);
  assert.ok(ripGuard >= 0, 'saved user RIP must be checked against the lower canonical boundary');
  assert.ok(rspGuard >= 0, 'saved user RSP must be checked against the lower canonical boundary');
  assert.ok(flagsMask >= 0, 'IOPL, NT, and VM must be cleared from restored user RFLAGS');
  assert.ok(ripGuard < rspGuard && rspGuard < flagsMask && flagsMask < sysret,
    'RIP/RSP validation and RFLAGS sanitization must occur before SYSRETQ');
});

test('54.7 common SYSRETQ path rejects user RIP/RSP below the unmapped null guard page', () => {
  assert.ok(findBytes([0x48, 0xba, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x48, 0x39, 0xd3]) >= 0,
    'lower bound 0x1000 must be compared against saved user context');
  assert.ok(countBytes([0x48, 0x39, 0xd3]) >= 4,
    'both upper and lower canonical bounds must be checked for RIP and RSP');
});

test('54.8 setiap thread memperoleh rentang stack kernel virtual yang berbeda', () => {
  const a = new Thread(91001, 910, 0x1000n);
  const b = new Thread(91002, 910, 0x1000n);
  assert.notEqual(a.stackBase, b.stackBase, 'dua thread tidak boleh berbagi stack kernel');
  assert.notEqual(a.kernelStackTop, b.kernelStackTop, 'puncak stack kernel harus unik');
  assert.ok(a.stackBase >= 0xffff_8000_0000_0000n);
  assert.ok(b.stackBase >= 0xffff_8000_0000_0000n);
});

test('54.9 allocator mempertahankan guard gap minimal 4 KiB antarrentang stack', () => {
  const a = new Thread(92001, 920, 0x1000n);
  const b = new Thread(92002, 920, 0x1000n);
  const lower = a.stackBase < b.stackBase ? a : b;
  const upper = a.stackBase < b.stackBase ? b : a;
  const end = lower.stackBase + BigInt(lower.stackSize);
  assert.ok(upper.stackBase - end >= BigInt(Thread.KERNEL_STACK_GUARD_BYTES),
    'harus ada jarak virtual minimal satu halaman di antara stack');
});

test('54.10 allocator menolak ukuran stack tidak valid tanpa menghabiskan ruang alamat', () => {
  assert.throws(() => Thread.allocateKernelStackBase(0), RangeError);
  assert.throws(() => Thread.allocateKernelStackBase(Number.NaN), RangeError);
  assert.throws(() => Thread.allocateKernelStackBase(4097), RangeError);
});

test('54.11 konstruktor menolak stack kernel eksplisit di ruang pengguna', () => {
  assert.throws(() => new Thread(93001, 930, 0n, 0x0000_0000_0040_0000n), RangeError);
});

test('54.12 konstruktor menolak basis stack kernel yang tidak selaras halaman', () => {
  assert.throws(() => new Thread(93002, 930, 0n, 0xffff_8000_3000_0001n), RangeError);
});

test('54.13 ukuran stack tidak valid tetap ditolak saat basis diberikan eksplisit', () => {
  assert.throws(() => new Thread(93003, 930, 0n, 0xffff_8000_3000_0000n, 4097), RangeError);
});

test('54.14 konstruktor menolak rentang stack yang melampaui higher-half', () => {
  assert.throws(() => new Thread(
    93004, 930, 0n, 0xffff_ffff_ffff_f000n, 16384
  ), RangeError);
});

test('54.15 konstruktor menerima rentang stack kernel eksplisit yang valid', () => {
  const thread = new Thread(93005, 930, 0n, 0xffff_8000_3000_0000n, 16384);
  assert.equal(thread.stackBase, 0xffff_8000_3000_0000n);
  assert.equal(thread.kernelStackTop % 16n, 0n);
});

test('54.16 dua thread tidak dapat mendaftarkan rentang stack eksplisit yang sama atau bertumpuk', () => {
  assert.throws(() => new Thread(93006, 930, 0n, 0xffff_8000_3000_0000n, 16384), RangeError);
  assert.throws(() => new Thread(93007, 930, 0n, 0xffff_8000_3000_1000n, 4096), RangeError);
});

test('54.17 rentang eksplisit tidak dapat mengambil rentang yang sudah dialokasikan allocator', () => {
  const allocatedBase = Thread.allocateKernelStackBase(16384);
  assert.throws(() => new Thread(93008, 930, 0n, allocatedBase, 16384), RangeError);
});

test('54.18 konstruktor menolak stack baru yang masuk ke guard gap stack sebelumnya', () => {
  const base = 0xffff_8000_4000_0000n;
  new Thread(94001, 940, 0n, base, 16384);
  assert.throws(() => new Thread(94002, 940, 0n, base + 16384n, 4096), RangeError);
});

test('54.19 konstruktor menerima stack setelah guard gap penuh terlewati', () => {
  const base = 0xffff_8000_5000_0000n;
  const first = new Thread(95001, 950, 0n, base, 16384);
  const second = new Thread(95002, 950, 0n, base + 20480n, 4096);
  assert.equal(second.stackBase - (first.stackBase + BigInt(first.stackSize)),
    BigInt(Thread.KERNEL_STACK_GUARD_BYTES));
});

test('54.20 TSS.RSP0 menolak alamat user dan alamat non-canonical', () => {
  const gdt = new GDT64Manager();
  const previous = gdt.getKernelStack();
  assert.throws(() => gdt.setKernelStack(0x0000_7FFF_FFFF_F000n), RangeError);
  assert.throws(() => gdt.setKernelStack(0x0000_8000_0000_0000n), RangeError);
  assert.equal(gdt.getKernelStack(), previous, 'RSP0 lama harus tetap utuh setelah input ditolak');
});

test('54.21 TSS.RSP0 menolak pointer kernel yang tidak selaras 16-byte', () => {
  const gdt = new GDT64Manager();
  const previous = gdt.getKernelStack();
  assert.throws(() => gdt.setKernelStack(0xFFFF_8000_1000_4008n), RangeError);
  assert.equal(gdt.getKernelStack(), previous, 'RSP0 tidak boleh berubah setelah alignment gagal');
});

test('54.22 TSS.RSP0 menolak nilai runtime non-bigint', () => {
  const gdt = new GDT64Manager();
  const previous = gdt.getKernelStack();
  assert.throws(() => gdt.setKernelStack('0xffff800010004000' as unknown as bigint), RangeError);
  assert.equal(gdt.getKernelStack(), previous, 'RSP0 tidak boleh berubah setelah tipe input gagal');
});

test('54.23 TSS.RSP0 menerima stack higher-half canonical yang selaras 16-byte', () => {
  const gdt = new GDT64Manager();
  const next = 0xFFFF_8000_2000_7FF0n;
  gdt.setKernelStack(next);
  assert.equal(gdt.getKernelStack(), next);
});

test('54.24 schedule() menyinkronkan TSS.RSP0 dengan stack thread Ring 3 yang aktif', () => {
  GDT64Manager.resetInstance();
  const scheduler = new KernelScheduler();
  const thread = new Thread(96001, 960, 0x4000n, undefined, 16384, 3, true);
  scheduler.addThread(thread);
  assert.equal(scheduler.schedule(), thread);
  assert.equal(scheduler.getCurrentThread(), thread);
  assert.equal(GDT64Manager.getInstance().getKernelStack(), thread.kernelStackTop);
});

test('54.25 yield() memperbarui TSS.RSP0 ketika CPU berpindah ke thread berikutnya', () => {
  GDT64Manager.resetInstance();
  const scheduler = new KernelScheduler();
  const first = new Thread(96002, 961, 0x5000n, undefined, 16384, 3, true);
  const second = new Thread(96003, 962, 0x6000n, undefined, 16384, 3, true);
  scheduler.addThread(first);
  assert.equal(scheduler.schedule(), first);
  scheduler.addThread(second);
  assert.equal(scheduler.yield(), true);
  assert.equal(scheduler.getCurrentThread(), second);
  assert.equal(GDT64Manager.getInstance().getKernelStack(), second.kernelStackTop);
});

test('54.26 tick() saat CPU idle mengaktifkan thread dan memperbarui TSS.RSP0', () => {
  GDT64Manager.resetInstance();
  const scheduler = new KernelScheduler();
  const thread = new Thread(96004, 963, 0x7000n, undefined, 16384, 3, true);
  scheduler.addThread(thread);
  scheduler.tick();
  assert.equal(scheduler.getCurrentThread(), thread);
  assert.equal(GDT64Manager.getInstance().getKernelStack(), thread.kernelStackTop);
});

console.log(`HASIL PHASE 54.1–54.26: ${passed} LULUS, 0 GAGAL`);
