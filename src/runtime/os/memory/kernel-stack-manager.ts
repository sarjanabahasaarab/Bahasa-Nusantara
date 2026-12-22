/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - Physical backing and guard-page policy for kernel thread stacks.
 *
 * This manager operates on the VirtualMemoryManager model. The native x86-64
 * page-table activation/TLB invalidation path must still consume the same
 * mappings before this can be considered hardware-enforced protection.
 */
import { KernelABI } from '../abi/kernel-abi.js';
import { Thread } from '../process/thread.js';
import { PAGE_SIZE, PagePermissions } from './types.js';
import { VirtualMemoryManager } from './virtual-memory.js';

export interface KernelStackMapping {
  readonly threadId: number;
  readonly stackBase: bigint;
  readonly stackTop: bigint;
  readonly stackSize: number;
  readonly guardBelow: bigint;
  readonly guardAbove: bigint;
  readonly mappedPages: readonly bigint[];
}

export class KernelStackManager {
  private readonly mappings = new Map<number, KernelStackMapping>();

  constructor(private readonly memory: VirtualMemoryManager) {}

  /**
   * Back every page in a thread's reserved stack with a PMM-owned frame.
   * The page immediately below the stack and the page immediately above it
   * must remain absent, forming unmapped guard pages on both boundaries.
   * Kernel pages are supervisor RW and deliberately lack PagePermissions.USER.
   */
  public mapThreadStack(thread: Thread): KernelStackMapping {
    if (this.mappings.has(thread.tid)) {
      throw new Error(`Stack kernel thread ${thread.tid} sudah dipetakan.`);
    }
    Thread.validateKernelStackRange(thread.stackBase, thread.stackSize);
    const size = BigInt(thread.stackSize);
    const endExclusive = thread.stackBase + size;
    const guardBelow = thread.stackBase - BigInt(PAGE_SIZE);
    const guardAbove = endExclusive;

    if (thread.stackBase < KernelABI.MEMORY_LAYOUT.kernelSpaceStart + BigInt(PAGE_SIZE) ||
        endExclusive + BigInt(PAGE_SIZE) > KernelABI.MEMORY_LAYOUT.kernelSpaceEnd + 1n) {
      throw new RangeError('Stack kernel tidak menyediakan ruang untuk guard page bawah dan atas.');
    }
    if (this.memory.translate(guardBelow) !== null || this.memory.translate(guardAbove) !== null) {
      throw new Error('Guard page stack kernel harus tidak terpetakan sebelum alokasi.');
    }

    const pages: bigint[] = [];
    for (let address = thread.stackBase; address < endExclusive; address += BigInt(PAGE_SIZE)) {
      if (this.memory.translate(address) !== null) {
        for (const mapped of pages) this.memory.unmapPage(mapped, true);
        throw new Error(`Halaman stack kernel sudah dipetakan: 0x${address.toString(16)}`);
      }
      const frame = this.memory.allocateAndMap(address, PagePermissions.READ_WRITE);
      if (frame === null) {
        for (const mapped of pages) this.memory.unmapPage(mapped, true);
        throw new Error('Memori fisik tidak cukup untuk memetakan seluruh stack kernel.');
      }
      pages.push(address);
    }

    const mapping: KernelStackMapping = Object.freeze({
      threadId: thread.tid,
      stackBase: thread.stackBase,
      stackTop: thread.kernelStackTop,
      stackSize: thread.stackSize,
      guardBelow,
      guardAbove,
      mappedPages: Object.freeze([...pages]),
    });
    this.mappings.set(thread.tid, mapping);
    return mapping;
  }

  /** Unmap stack pages and return only manager-owned frames to the PMM. */
  public unmapThreadStack(threadId: number): boolean {
    const mapping = this.mappings.get(threadId);
    if (!mapping) return false;
    // Preflight seluruh rentang agar pelepasan tidak meninggalkan setengah
    // stack ter-unmap bila invariant pemetaan sudah rusak.
    for (const address of mapping.mappedPages) {
      if (this.memory.translate(address) === null) {
        throw new Error(`Pemetaan stack thread ${threadId} hilang saat pelepasan.`);
      }
    }
    for (const address of mapping.mappedPages) {
      if (!this.memory.unmapPage(address, true)) {
        throw new Error(`Gagal melepas halaman stack thread ${threadId}.`);
      }
    }
    this.mappings.delete(threadId);
    return true;
  }

  public getMapping(threadId: number): KernelStackMapping | null {
    return this.mappings.get(threadId) ?? null;
  }

  public getMappedThreadCount(): number {
    return this.mappings.size;
  }
}
