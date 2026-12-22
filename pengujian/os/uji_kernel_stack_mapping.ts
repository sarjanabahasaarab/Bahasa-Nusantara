/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Kernel-stack physical mapping and unmapped guard-page regression.
 */
import assert from 'node:assert/strict';
import { Thread } from '../../src/runtime/os/process/thread.js';
import { KernelStackManager } from '../../src/runtime/os/memory/kernel-stack-manager.js';
import { PhysicalMemoryManager } from '../../src/runtime/os/memory/physical-memory.js';
import { VirtualMemoryManager } from '../../src/runtime/os/memory/virtual-memory.js';
import { PAGE_SIZE, PagePermissions } from '../../src/runtime/os/memory/types.js';
import { KernelScheduler } from '../../src/runtime/os/scheduler/kernel-scheduler.js';
import { ReadyQueue } from '../../src/runtime/os/scheduler/ready-queue.js';
import { ThreadState } from '../../src/runtime/os/process/types.js';
import { GDT64Manager } from '../../src/runtime/os/hal/gdt-tss.js';

let passed = 0;
function test(name: string, run: () => void): void {
  run();
  passed++;
  console.log('[LULUS] ' + name);
}
function setup(bytes = 64 * PAGE_SIZE): {
  pmm: PhysicalMemoryManager;
  vmm: VirtualMemoryManager;
  stacks: KernelStackManager;
} {
  const pmm = new PhysicalMemoryManager(bytes, 0x0100_0000n);
  const vmm = new VirtualMemoryManager(pmm, 0x0020_0000n);
  return { pmm, vmm, stacks: new KernelStackManager(vmm) };
}
function makeThread(tid: number, size = 16 * 1024): Thread {
  return new Thread(tid, tid, 0x4000n, undefined, size, 3, false);
}

console.log('=== NUSANTARA: PHYSICAL KERNEL STACK & GUARD PAGE ===');

test('55.1 setiap halaman stack kernel dipetakan ke frame fisik PMM', () => {
  const { pmm, vmm, stacks } = setup();
  const thread = makeThread(55001);
  const mapping = stacks.mapThreadStack(thread);
  assert.equal(mapping.mappedPages.length, thread.stackSize / PAGE_SIZE);
  for (const address of mapping.mappedPages) {
    assert.notEqual(vmm.translate(address), null);
    assert.equal(vmm.getPermissions(address), PagePermissions.READ_WRITE);
  }
  assert.equal(pmm.getFreeFrameCount(), 64 - mapping.mappedPages.length);
});

test('55.2 stack kernel hanya supervisor dan dapat ditulis Ring 0', () => {
  const { vmm, stacks } = setup();
  const thread = makeThread(55002);
  stacks.mapThreadStack(thread);
  assert.equal(vmm.checkAccess(thread.stackBase, 'write', false), true);
  assert.equal(vmm.checkAccess(thread.stackBase, 'write', true), false);
  assert.equal((vmm.getPermissions(thread.stackBase)! & PagePermissions.USER), 0);
});

test('55.3 guard page bawah dan atas tetap tidak terpetakan', () => {
  const { vmm, stacks } = setup();
  const thread = makeThread(55003);
  const mapping = stacks.mapThreadStack(thread);
  assert.equal(vmm.translate(mapping.guardBelow), null);
  assert.equal(vmm.translate(mapping.guardAbove), null);
  assert.equal(vmm.getPermissions(mapping.guardBelow), null);
  assert.equal(vmm.getPermissions(mapping.guardAbove), null);
});

test('55.4 kekurangan frame membatalkan seluruh pemetaan dan mengembalikan frame', () => {
  const { pmm, vmm, stacks } = setup(2 * PAGE_SIZE);
  const thread = makeThread(55004);
  const freeBefore = pmm.getFreeFrameCount();
  const mappedBefore = vmm.getMappedPageCount();
  assert.throws(() => stacks.mapThreadStack(thread), /Memori fisik tidak cukup/);
  assert.equal(pmm.getFreeFrameCount(), freeBefore);
  assert.equal(vmm.getMappedPageCount(), mappedBefore);
  assert.equal(stacks.getMappedThreadCount(), 0);
  assert.equal(vmm.translate(thread.stackBase), null);
});

test('55.5 pemetaan ganda ditolak tanpa mengubah jumlah frame', () => {
  const { pmm, stacks } = setup();
  const thread = makeThread(55005);
  stacks.mapThreadStack(thread);
  const freeAfterFirst = pmm.getFreeFrameCount();
  assert.throws(() => stacks.mapThreadStack(thread), /sudah dipetakan/);
  assert.equal(pmm.getFreeFrameCount(), freeAfterFirst);
  assert.equal(stacks.getMappedThreadCount(), 1);
});

test('55.6 alamat stack yang telah dipetakan pihak lain ditolak tanpa overwrite', () => {
  const { pmm, vmm, stacks } = setup();
  const thread = makeThread(55006);
  const externalFrame = pmm.allocateFrame();
  assert.notEqual(externalFrame, null);
  vmm.mapPage(thread.stackBase, externalFrame!, PagePermissions.READ_WRITE);
  const mappedBefore = vmm.getMappedPageCount();
  assert.throws(() => stacks.mapThreadStack(thread), /sudah dipetakan/);
  assert.equal(vmm.translate(thread.stackBase), externalFrame);
  assert.equal(vmm.getMappedPageCount(), mappedBefore);
});

test('55.7 pelepasan stack menghapus mapping dan mengembalikan seluruh frame', () => {
  const { pmm, vmm, stacks } = setup();
  const thread = makeThread(55007);
  const freeBefore = pmm.getFreeFrameCount();
  const mapping = stacks.mapThreadStack(thread);
  assert.equal(stacks.unmapThreadStack(thread.tid), true);
  assert.equal(stacks.unmapThreadStack(thread.tid), false);
  assert.equal(stacks.getMapping(thread.tid), null);
  assert.equal(stacks.getMappedThreadCount(), 0);
  assert.equal(pmm.getFreeFrameCount(), freeBefore);
  for (const address of mapping.mappedPages) assert.equal(vmm.translate(address), null);
});

test('55.8 metadata stack mempertahankan puncak stack milik thread', () => {
  const { stacks } = setup();
  const thread = makeThread(55008, 8 * PAGE_SIZE);
  const mapping = stacks.mapThreadStack(thread);
  assert.equal(mapping.stackBase, thread.stackBase);
  assert.equal(mapping.stackTop, thread.kernelStackTop);
  assert.equal(mapping.stackSize, thread.stackSize);
});

test('55.9 scheduler memetakan stack fisik sebelum mengarahkan TSS ke thread aktif', () => {
  GDT64Manager.resetInstance();
  const { vmm, stacks } = setup();
  const thread = makeThread(55009);
  const scheduler = new KernelScheduler(undefined, stacks);
  scheduler.addThread(thread);
  assert.equal(scheduler.schedule(), thread);
  assert.equal(GDT64Manager.getInstance().getKernelStack(), thread.kernelStackTop);
  assert.notEqual(vmm.translate(thread.stackBase), null);
  assert.equal(vmm.checkAccess(thread.stackBase, 'write', true), false);
  assert.equal(stacks.getMappedThreadCount(), 1);
});

test('55.10 konflik pada halaman tengah membatalkan halaman sebelumnya tanpa merusak mapping eksternal', () => {
  const { pmm, vmm, stacks } = setup();
  const thread = makeThread(55010);
  const conflictAddress = thread.stackBase + BigInt(PAGE_SIZE);
  const externalFrame = pmm.allocateFrame();
  assert.notEqual(externalFrame, null);
  vmm.mapPage(conflictAddress, externalFrame!, PagePermissions.READ_WRITE);
  const freeBefore = pmm.getFreeFrameCount();
  const mappedBefore = vmm.getMappedPageCount();
  assert.throws(() => stacks.mapThreadStack(thread), /sudah dipetakan/);
  assert.equal(vmm.translate(thread.stackBase), null);
  assert.equal(vmm.translate(conflictAddress), externalFrame);
  assert.equal(vmm.getMappedPageCount(), mappedBefore);
  assert.equal(pmm.getFreeFrameCount(), freeBefore);
  assert.equal(stacks.getMappedThreadCount(), 0);
});


test('55.11 kegagalan pelepasan sementara mempertahankan metadata dan dapat dicoba ulang', () => {
  const { pmm, vmm, stacks } = setup();
  const thread = makeThread(55011);
  const freeBefore = pmm.getFreeFrameCount();
  const mapping = stacks.mapThreadStack(thread);
  const originalUnmap = vmm.unmapPage.bind(vmm);
  let failOnce = true;
  vmm.unmapPage = ((address: bigint, freePhysicalFrame = true): boolean => {
    if (address === mapping.mappedPages[0] && failOnce) {
      failOnce = false;
      return false;
    }
    return originalUnmap(address, freePhysicalFrame);
  }) as typeof vmm.unmapPage;

  assert.throws(() => stacks.unmapThreadStack(thread.tid), /belum selesai/);
  const pending = stacks.getMapping(thread.tid);
  assert.notEqual(pending, null);
  assert.deepEqual(pending!.mappedPages, [mapping.mappedPages[0]]);
  assert.equal(vmm.translate(mapping.mappedPages[0]), mapping.physicalFrames[0]);
  assert.equal(stacks.unmapThreadStack(thread.tid), true);
  assert.equal(stacks.getMapping(thread.tid), null);
  assert.equal(pmm.getFreeFrameCount(), freeBefore);
});

test('55.12 mapping pengganti tidak pernah dilepas sebagai frame milik stack', () => {
  const { pmm, vmm, stacks } = setup();
  const thread = makeThread(55012);
  const mapping = stacks.mapThreadStack(thread);
  const replacement = pmm.allocateFrame();
  assert.notEqual(replacement, null);
  vmm.mapPage(thread.stackBase, replacement!, PagePermissions.READ_WRITE);

  assert.throws(() => stacks.unmapThreadStack(thread.tid), /belum selesai/);
  assert.equal(vmm.translate(thread.stackBase), replacement);
  assert.equal(stacks.getMapping(thread.tid)!.mappedPages[0], thread.stackBase);
  assert.equal(stacks.getMapping(thread.tid)!.physicalFrames[0], mapping.physicalFrames[0]);
  assert.equal(stacks.getMappedThreadCount(), 1);
});

test('55.13 kegagalan pemetaan stack mengembalikan kandidat ke antrean untuk dicoba ulang', () => {
  GDT64Manager.resetInstance();
  const { vmm, stacks } = setup();
  const thread = makeThread(55013);
  const scheduler = new KernelScheduler(undefined, stacks);
  const originalMap = stacks.mapThreadStack.bind(stacks);
  let failOnce = true;
  stacks.mapThreadStack = ((candidate: Thread) => {
    if (failOnce) {
      failOnce = false;
      throw new Error('kegagalan PMM sementara');
    }
    return originalMap(candidate);
  }) as typeof stacks.mapThreadStack;

  scheduler.addThread(thread);
  assert.throws(() => scheduler.schedule(), /kegagalan PMM sementara/);
  assert.equal(scheduler.getCurrentThread(), null);
  assert.equal(thread.state, 'READY');
  assert.equal(scheduler.getThreadCount(), 1);
  assert.equal(stacks.getMappedThreadCount(), 0);

  assert.equal(scheduler.schedule(), thread);
  assert.equal(thread.state, 'RUNNING');
  assert.equal(scheduler.getCurrentThread(), thread);
  assert.notEqual(vmm.translate(thread.stackBase), null);
  assert.equal(GDT64Manager.getInstance().getKernelStack(), thread.kernelStackTop);
});

test('55.14 kegagalan stack kandidat mempertahankan thread sebelumnya yang masih berjalan', () => {
  GDT64Manager.resetInstance();
  const { vmm, stacks } = setup();
  const running = makeThread(55014);
  const candidate = makeThread(55015);
  const scheduler = new KernelScheduler(undefined, stacks);
  scheduler.addThread(running);
  assert.equal(scheduler.schedule(), running);

  const originalMap = stacks.mapThreadStack.bind(stacks);
  let failOnce = true;
  stacks.mapThreadStack = ((thread: Thread) => {
    if (thread.tid === candidate.tid && failOnce) {
      failOnce = false;
      throw new Error('kegagalan pemetaan kandidat');
    }
    return originalMap(thread);
  }) as typeof stacks.mapThreadStack;

  scheduler.addThread(candidate);
  assert.throws(() => scheduler.schedule(), /kegagalan pemetaan kandidat/);
  assert.equal(scheduler.getCurrentThread(), running);
  assert.equal(running.state, 'RUNNING');
  assert.equal(candidate.state, 'READY');
  assert.equal(scheduler.getThreadCount(), 2);
  assert.notEqual(vmm.translate(running.stackBase), null);

  assert.equal(scheduler.schedule(), candidate);
  assert.equal(candidate.state, 'RUNNING');
  assert.equal(scheduler.getCurrentThread(), candidate);
  assert.equal(scheduler.getThreadCount(), 2);
});

test('55.19 diagnostik dan ukuran antrean mengabaikan thread stale yang tidak lagi READY', () => {
  const queue = new ReadyQueue();
  const stale = makeThread(55024);
  queue.enqueue(stale);
  stale.state = ThreadState.BLOCKED;
  assert.equal(queue.size(), 0);
  assert.equal(queue.isEmpty(), true);
  assert.equal(queue.getRunnableThreadCount(), 0);

  const scheduler = new KernelScheduler();
  const queued = makeThread(55025);
  scheduler.addThread(queued);
  queued.state = ThreadState.WAITING;
  assert.equal(scheduler.getDiagnostics().readyThreadCount, 0);
  assert.equal(scheduler.getThreadCount(), 0);
});

test('55.16 enqueue idempoten dan memindahkan thread ke bucket prioritas terbaru', () => {
  const queue = new ReadyQueue();
  const thread = makeThread(55017);
  queue.enqueue(thread);
  queue.enqueue(thread);
  assert.equal(queue.size(), 1);
  thread.priority = 5;
  queue.enqueue(thread);
  assert.equal(queue.size(), 1);
  assert.equal(queue.dequeue(), thread);
  assert.equal(queue.isEmpty(), true);
});

test('55.17 enqueue menolak thread yang sedang RUNNING, BLOCKED, WAITING, atau TERMINATED', () => {
  const queue = new ReadyQueue();
  const running = makeThread(55018);
  running.state = 'RUNNING' as ThreadState;
  queue.enqueue(running);
  assert.equal(queue.size(), 0);

  const blocked = makeThread(55019);
  blocked.state = 'BLOCKED' as ThreadState;
  queue.enqueue(blocked);
  assert.equal(queue.size(), 0);

  const waiting = makeThread(55020);
  waiting.state = 'WAITING' as ThreadState;
  queue.enqueue(waiting);
  assert.equal(queue.size(), 0);

  const terminated = makeThread(55021);
  terminated.state = 'TERMINATED' as ThreadState;
  queue.enqueue(terminated);
  assert.equal(queue.size(), 0);
  assert.equal(terminated.state, 'TERMINATED');
});

test('55.18 clear mengosongkan antrean dan mengembalikan thread READY ke CREATED', () => {
  const queue = new ReadyQueue();
  const first = makeThread(55022);
  const second = makeThread(55023);
  queue.enqueue(first);
  queue.enqueue(second);
  assert.equal(queue.size(), 2);

  queue.clear();
  assert.equal(queue.size(), 0);
  assert.equal(queue.isEmpty(), true);
  assert.equal(first.state, 'CREATED');
  assert.equal(second.state, 'CREATED');

  // Thread yang telah dikembalikan ke CREATED dapat dijadwalkan ulang.
  queue.enqueue(first);
  assert.equal(queue.dequeue(), first);
  assert.equal(first.state, 'RUNNING');
});

test('55.15 remove menemukan thread walau prioritas berubah setelah enqueue dan membersihkan duplikat', () => {
  const queue = new ReadyQueue();
  const thread = makeThread(55016);
  queue.enqueue(thread);
  // Simulasikan entri ganda akibat jalur pemulihan yang dipanggil dua kali.
  queue.enqueue(thread);
  assert.equal(queue.size(), 2);

  thread.priority = 5;
  assert.equal(queue.remove(thread), true);
  assert.equal(queue.size(), 0);
  assert.equal(queue.isEmpty(), true);
  assert.equal(queue.remove(thread), false);
});

console.log(`HASIL KERNEL STACK MAPPING: ${passed} LULUS, 0 GAGAL`);
