/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - Kernel & User Thread Representation (TCB)
 * Target Milestone: Phase 50 (v0.50.0)
 */

import { ThreadID, ProcessID, ThreadState } from './types';
import { RegisterContext } from '../abi/types';
import { KernelABI } from '../abi/kernel-abi';
import { SegmentSelector } from '../hal/gdt-tss';

export class Thread {
  /**
   * Alamat awal arena stack kernel virtual untuk thread yang dibuat melalui
   * konstruktor default. Setiap arena dipisahkan guard gap 4 KiB. Ini hanya
   * reservasi alamat virtual; pemetaan halaman fisik dan guard PTE harus
   * dilakukan oleh subsistem memori sebelum thread dijalankan pada CPU.
   */
  public static readonly KERNEL_STACK_GUARD_BYTES = 4096;

  /**
   * Validasi rentang stack kernel, termasuk alamat eksplisit dari pemanggil.
   * Validasi ini tidak memetakan halaman dan tidak membuktikan bahwa rentang
   * tersebut sudah dicadangkan pada page table perangkat keras.
   */
  public static validateKernelStackRange(stackBase: bigint, stackSize: number): void {
    if (!Number.isSafeInteger(stackSize) || stackSize < 4096 || stackSize % 4096 !== 0) {
      throw new RangeError('Ukuran stack kernel harus kelipatan halaman 4096 byte dan minimal satu halaman.');
    }
    if (typeof stackBase !== 'bigint' ||
        stackBase < KernelABI.MEMORY_LAYOUT.kernelSpaceStart ||
        stackBase > KernelABI.MEMORY_LAYOUT.kernelSpaceEnd ||
        stackBase % 4096n !== 0n) {
      throw new RangeError('Basis stack kernel harus alamat higher-half kanonikal dan selaras halaman.');
    }
    const endExclusive = stackBase + BigInt(stackSize);
    if (endExclusive <= stackBase ||
        endExclusive > KernelABI.MEMORY_LAYOUT.kernelSpaceEnd + 1n) {
      throw new RangeError('Rentang stack kernel melampaui ruang alamat higher-half.');
    }
    if ((endExclusive - 16n) % 16n !== 0n) {
      throw new RangeError('Puncak stack kernel harus selaras 16 byte.');
    }
  }
  private static nextKernelStackBase = 0xFFFF_8000_2000_0000n;
  private static readonly reservedKernelStackRanges: Array<{
    base: bigint;
    endExclusive: bigint;
  }> = [];

  private static reserveKernelStackRange(stackBase: bigint, stackSize: number): void {
    this.validateKernelStackRange(stackBase, stackSize);
    const stackEndExclusive = stackBase + BigInt(stackSize);
    const reservationEndExclusive = stackEndExclusive + BigInt(this.KERNEL_STACK_GUARD_BYTES);
    if (reservationEndExclusive <= stackEndExclusive ||
        reservationEndExclusive > KernelABI.MEMORY_LAYOUT.kernelSpaceEnd + 1n) {
      throw new RangeError('Rentang guard stack kernel melampaui ruang alamat higher-half.');
    }
    const overlaps = this.reservedKernelStackRanges.some(range =>
      stackBase < range.endExclusive && range.base < reservationEndExclusive
    );
    if (overlaps) {
      throw new RangeError('Rentang stack atau guard gap bertumpuk dengan reservasi thread lain.');
    }
    this.reservedKernelStackRanges.push({ base: stackBase, endExclusive: reservationEndExclusive });
  }

  public static allocateKernelStackBase(stackSize = KernelABI.KERNEL_STACK_SIZE_BYTES): bigint {
    if (!Number.isSafeInteger(stackSize) || stackSize < 4096 || stackSize % 4096 !== 0) {
      throw new RangeError('Ukuran stack kernel harus kelipatan halaman 4096 byte dan minimal satu halaman.');
    }

    const base = this.nextKernelStackBase;
    const endExclusive = base + BigInt(stackSize);
    const next = KernelABI.alignUp(
      endExclusive + BigInt(this.KERNEL_STACK_GUARD_BYTES),
      4096
    );

    if (
      base < KernelABI.MEMORY_LAYOUT.kernelSpaceStart ||
      endExclusive <= base ||
      endExclusive > KernelABI.MEMORY_LAYOUT.kernelSpaceEnd ||
      next <= endExclusive
    ) {
      throw new RangeError('Ruang alamat virtual stack kernel habis atau tidak kanonikal.');
    }

    this.reserveKernelStackRange(base, stackSize);
    this.nextKernelStackBase = next;
    return base;
  }
  public state: ThreadState = ThreadState.CREATED;
  public registers: RegisterContext;
  public readonly stackBase: bigint;
  public readonly stackSize: number;
  public readonly kernelStackTop: bigint;
  public userStackTop?: bigint;
  public isUserMode: boolean = false;
  public priority: number; // 1 (terendah) .. 5 (tertinggi)
  public quantumRemaining: number;
  public totalCpuTicks: number = 0;

  public get context(): RegisterContext {
    return this.registers;
  }

  public set context(val: RegisterContext) {
    this.registers = val;
  }

  public get processId(): ProcessID {
    return this.pid;
  }

  constructor(
    public readonly tid: ThreadID,
    public readonly pid: ProcessID,
    entryPointOrPriority: bigint | number = 0n,
    stackBase: bigint | undefined = undefined,
    stackSize: number = KernelABI.KERNEL_STACK_SIZE_BYTES,
    priority: number = 3,
    isUserMode: boolean = false
  ) {
    const resolvedStackBase = stackBase ?? Thread.allocateKernelStackBase(stackSize);
    if (stackBase !== undefined) {
      Thread.reserveKernelStackRange(resolvedStackBase, stackSize);
    }
    this.stackBase = resolvedStackBase;
    this.stackSize = stackSize;
    this.kernelStackTop = this.stackBase + BigInt(stackSize) - 16n;
    this.isUserMode = isUserMode;

    let entry = 0n;
    let prio = priority;
    if (typeof entryPointOrPriority === 'number') {
      prio = entryPointOrPriority;
      entry = 0n;
    } else {
      entry = entryPointOrPriority;
    }

    this.priority = Math.max(1, Math.min(5, prio));
    this.quantumRemaining = this.priority * 10;

    this.registers = KernelABI.createDefaultRegisters();
    this.registers.rip = entry;

    if (this.isUserMode) {
      this.registers.cs = SegmentSelector.USER_CODE; // 0x23 (Ring 3)
      this.registers.ss = SegmentSelector.USER_DATA; // 0x1B (Ring 3)
      this.registers.rsp = 0x0000_7FFF_FFFF_0000n;
      this.registers.rbp = this.registers.rsp;
    } else {
      this.registers.cs = SegmentSelector.KERNEL_CODE; // 0x08 (Ring 0)
      this.registers.ss = SegmentSelector.KERNEL_DATA; // 0x10 (Ring 0)
      this.registers.rsp = this.kernelStackTop;
      this.registers.rbp = this.registers.rsp;
    }
  }

  public setUserStack(stackTop: bigint): void {
    this.userStackTop = stackTop;
    this.registers.rsp = stackTop;
    this.registers.rbp = stackTop;
  }

  public saveContext(regs: RegisterContext): void {
    this.registers = { ...regs };
  }

  public restoreContext(): RegisterContext {
    return { ...this.registers };
  }
}
