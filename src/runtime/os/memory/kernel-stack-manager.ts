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
  /** Physical frames owned by this manager, in mappedPages order. */
  readonly physicalFrames: readonly bigint[];
}

interface OwnedStackPage {
  readonly address: bigint;
  readonly frame: bigint;
}

export class KernelStackManager {
  private readonly mappings = new Map<number, KernelStackMapping>();

  constructor(private readonly memory: VirtualMemoryManager) {}

  private createMapping(thread: Thread, pages: readonly OwnedStackPage[]): KernelStackMapping {
    return Object.freeze({
      threadId: thread.tid,
      stackBase: thread.stackBase,
      stackTop: thread.kernelStackTop,
      stackSize: thread.stackSize,
      guardBelow: thread.stackBase - BigInt(PAGE_SIZE),
      guardAbove: thread.stackBase + BigInt(thread.stackSize),
      mappedPages: Object.freeze(pages.map((page) => page.address)),
      physicalFrames: Object.freeze(pages.map((page) => page.frame)),
    });
  }

  /**
   * Best-effort rollback. Only unmaps a page while it still resolves to the
   * exact frame allocated by this manager; a replacement mapping is never
   * treated as owned. Pages that could not be safely released remain tracked
   * so a later unmapThreadStack call can retry instead of losing ownership.
   */
  private releaseOwnedPages(pages: readonly OwnedStackPage[]): OwnedStackPage[] {
    const remaining: OwnedStackPage[] = [];
    for (let index = pages.length - 1; index >= 0; index--) {
      const page = pages[index];
      const physical = this.memory.translate(page.address);
      if (physical === null) continue;
      if (physical !== page.frame || !this.memory.unmapPage(page.address, true)) {
        remaining.push(page);
      }
    }
    return remaining.reverse();
  }

  public mapThreadStack(thread: Thread): KernelStackMapping {
    if (this.mappings.has(thread.tid)) {
      throw new Error(`Stack kernel thread ${thread.tid} sudah dipetakan atau menunggu pembersihan.`);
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

    const pages: OwnedStackPage[] = [];
    try {
      for (let address = thread.stackBase; address < endExclusive; address += BigInt(PAGE_SIZE)) {
        if (this.memory.translate(address) !== null) {
          throw new Error(`Halaman stack kernel sudah dipetakan: 0x${address.toString(16)}`);
        }
        const frame = this.memory.allocateAndMap(address, PagePermissions.READ_WRITE);
        if (frame === null) {
          throw new Error('Memori fisik tidak cukup untuk memetakan seluruh stack kernel.');
        }
        pages.push({ address, frame });
      }
    } catch (error) {
      const remaining = this.releaseOwnedPages(pages);
      if (remaining.length > 0) {
        this.mappings.set(thread.tid, this.createMapping(thread, remaining));
        throw new Error(
          `Pemetaan stack thread ${thread.tid} gagal dan ${remaining.length} halaman belum aman dilepas; metadata dipertahankan untuk percobaan ulang. Penyebab: ${String(error)}`,
        );
      }
      throw error;
    }

    const mapping = this.createMapping(thread, pages);
    this.mappings.set(thread.tid, mapping);
    return mapping;
  }

  /**
   * Unmap only pages that still resolve to the exact PMM frames recorded at
   * allocation time. Successful pages are removed from the retry metadata;
   * a failure or ownership mismatch keeps the remaining pages tracked.
   */
  public unmapThreadStack(threadId: number): boolean {
    const mapping = this.mappings.get(threadId);
    if (!mapping) return false;

    const pages = mapping.mappedPages.map((address, index) => ({
      address,
      frame: mapping.physicalFrames[index],
    }));
    const remaining = this.releaseOwnedPages(pages);
    if (remaining.length === 0) {
      this.mappings.delete(threadId);
      return true;
    }

    this.mappings.set(threadId, Object.freeze({
      ...mapping,
      mappedPages: Object.freeze(remaining.map((page) => page.address)),
      physicalFrames: Object.freeze(remaining.map((page) => page.frame)),
    }));
    throw new Error(
      `Pelepasan stack thread ${threadId} belum selesai: ${remaining.length} halaman masih dipertahankan untuk keamanan.`,
    );
  }

  public getMapping(threadId: number): KernelStackMapping | null {
    return this.mappings.get(threadId) ?? null;
  }

  public getMappedThreadCount(): number {
    return this.mappings.size;
  }
}
