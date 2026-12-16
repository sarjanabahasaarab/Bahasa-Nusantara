/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - User Mode Stack Manager & ABI Frame Builder
 * Target Milestone: Phase 50 (v0.50.0)
 */

import { AddressSpace, UserRegionType } from '../memory/address-space';
import { PagePermissions, PAGE_SIZE } from '../memory/types';
import { KernelABI } from '../abi/kernel-abi';

export type UserStackMemoryWriter = (virtualAddress: bigint, data: Uint8Array) => boolean;

export interface UserStackOptions {
  stackTop?: bigint;
  stackSizeBytes?: number;
  hasGuardPage?: boolean;
  /** Backend tepercaya untuk menulis byte ke virtual memory proses. */
  writeMemory?: UserStackMemoryWriter;
}

export class UserStack {
  public static readonly DEFAULT_STACK_TOP = 0x0000_7FFF_FFFF_0000n;
  public static readonly DEFAULT_STACK_SIZE = 128 * 1024;
  public static readonly MAX_STACK_SIZE = 8 * 1024 * 1024;

  public readonly stackTop: bigint;
  public readonly stackBottom: bigint;
  public readonly sizeBytes: number;
  public readonly guardPageAddress: bigint;
  private readonly hasGuardPage: boolean;
  private readonly writeMemory: UserStackMemoryWriter;
  private readonly stackImage = new Map<bigint, number>();

  constructor(
    private readonly addressSpace: AddressSpace,
    options: UserStackOptions = {}
  ) {
    this.sizeBytes = options.stackSizeBytes ?? UserStack.DEFAULT_STACK_SIZE;
    this.stackTop = options.stackTop ?? UserStack.DEFAULT_STACK_TOP;
    this.stackBottom = this.stackTop - BigInt(this.sizeBytes);
    this.guardPageAddress = this.stackBottom - BigInt(PAGE_SIZE);
    this.hasGuardPage = options.hasGuardPage ?? true;
    this.writeMemory = options.writeMemory ?? ((address, bytes) => {
      for (let i = 0; i < bytes.length; i++) this.stackImage.set(address + BigInt(i), bytes[i]);
      return true;
    });

    this.validateLayout();
    this.allocateStack();
  }

  private validateLayout(): void {
    if (
      !Number.isSafeInteger(this.sizeBytes) ||
      this.sizeBytes < PAGE_SIZE ||
      this.sizeBytes > UserStack.MAX_STACK_SIZE ||
      this.sizeBytes % PAGE_SIZE !== 0
    ) {
      throw new RangeError('Ukuran stack pengguna harus kelipatan halaman dan berada dalam batas 4 KiB–8 MiB.');
    }
    if (
      typeof this.stackTop !== 'bigint' ||
      this.stackTop % BigInt(PAGE_SIZE) !== 0n ||
      this.stackTop % 16n !== 0n ||
      !KernelABI.isUserPointerValid(this.stackBottom, this.sizeBytes) ||
      !KernelABI.isUserPointerValid(this.stackTop - 1n, 1)
    ) {
      throw new RangeError('Rentang stack harus berada di ruang pengguna dan stackTop harus selaras 16 byte.');
    }
    if (this.guardPageAddress < KernelABI.MEMORY_LAYOUT.userSpaceStart) {
      throw new RangeError('Guard page stack berada di luar ruang pengguna.');
    }

    if (this.addressSpace.getRegion('user_stack')) {
      throw new Error('Address space sudah memiliki region user_stack.');
    }

    const regionStart = this.hasGuardPage ? this.stackBottom : this.guardPageAddress;
    const regionSize = this.hasGuardPage ? this.sizeBytes : this.sizeBytes + PAGE_SIZE;
    const regionEnd = regionStart + BigInt(regionSize);
    for (const region of this.addressSpace.getAllRegions()) {
      const existingEnd = region.virtualAddress + BigInt(region.sizeBytes);
      if (regionStart < existingEnd && region.virtualAddress < regionEnd) {
        throw new Error(`Stack bertumpuk dengan region memori ${region.id}.`);
      }
    }

    const firstPage = this.hasGuardPage ? this.stackBottom : this.guardPageAddress;
    for (let address = firstPage; address < this.stackTop; address += BigInt(PAGE_SIZE)) {
      if (this.addressSpace.translate(address) !== null) {
        throw new Error('Rentang stack bertumpuk dengan halaman yang sudah dipetakan.');
      }
    }
  }

  private allocateStack(): void {
    const mappedPages: bigint[] = [];
    const firstPage = this.hasGuardPage ? this.stackBottom : this.guardPageAddress;

    try {
      for (let address = firstPage; address < this.stackTop; address += BigInt(PAGE_SIZE)) {
        const frame = this.addressSpace.allocateAndMapUserPage(address, PagePermissions.USER_READ_WRITE);
        if (frame === null) throw new Error('Memori fisik tidak cukup untuk mengalokasikan stack pengguna.');
        mappedPages.push(address);
      }

      this.addressSpace.addRegion({
        id: 'user_stack',
        type: UserRegionType.STACK,
        virtualAddress: this.stackBottom,
        sizeBytes: this.sizeBytes,
        permissions: PagePermissions.USER_READ_WRITE,
        isShared: false,
        name: 'USER_STACK',
      });
    } catch (error) {
      for (const address of mappedPages) this.addressSpace.unmapPage(address, true);
      throw error;
    }
  }

  /**
   * Membentuk dan menulis argc/argv/envp serta string ke stack sesuai System V AMD64 ABI.
   * Menggunakan backend writeMemory jika tersedia, atau snapshot byte simulasi untuk model host.
   */
  public setupInitialFrame(
    argv: string[] = ['app.elf'],
    envp: string[] = ['LANG=id_ID.UTF-8', 'OS=NUSANTARA']
  ): bigint {
    if (!Array.isArray(argv) || !Array.isArray(envp) || argv.length > 256 || envp.length > 256) {
      throw new RangeError('argv/envp harus berupa array dengan maksimal 256 entri.');
    }

    const encoder = new TextEncoder();
    const pendingWrites: Array<{ address: bigint; bytes: Uint8Array }> = [];
    let cursor = this.stackTop;
    const storeStrings = (values: string[]): bigint[] => values.map(value => {
      if (typeof value !== 'string' || value.includes('\0')) {
        throw new TypeError('Argumen dan environment harus berupa string tanpa NUL internal.');
      }
      const bytes = encoder.encode(value + '\0');
      if (bytes.length > 32768) throw new RangeError('String argv/envp melebihi 32 KiB.');
      cursor -= BigInt(bytes.length);
      cursor &= ~7n;
      if (cursor < this.stackBottom) throw new RangeError('Data argv/envp melebihi kapasitas stack.');
      pendingWrites.push({ address: cursor, bytes });
      return cursor;
    });

    const argvPointers = storeStrings(argv);
    const envpPointers = storeStrings(envp);
    const wordCount = 1 + argvPointers.length + 1 + envpPointers.length + 1;
    const tableBytes = wordCount * 8;
    const frameAddress = (cursor - BigInt(tableBytes)) & ~15n;
    if (frameAddress < this.stackBottom) {
      throw new RangeError('Initial stack frame tidak muat dalam stack yang dialokasikan.');
    }

    const table = new Uint8Array(Number(cursor - frameAddress));
    const view = new DataView(table.buffer);
    let offset = 0;
    view.setBigUint64(offset, BigInt(argvPointers.length), true);
    offset += 8;
    for (const pointer of argvPointers) {
      view.setBigUint64(offset, pointer, true);
      offset += 8;
    }
    offset += 8; // argv NULL
    for (const pointer of envpPointers) {
      view.setBigUint64(offset, pointer, true);
      offset += 8;
    }
    // envp NULL sudah nol dari inisialisasi Uint8Array.
    pendingWrites.push({ address: frameAddress, bytes: table });

    // Semua validasi ukuran selesai sebelum backend dipanggil.
    for (const write of pendingWrites) {
      if (!this.writeMemory(write.address, write.bytes)) {
        throw new Error(`Gagal menulis initial stack frame pada alamat 0x${write.address.toString(16)}.`);
      }
    }
    return frameAddress;
  }

  /** Baca salinan byte dari snapshot simulasi; null jika backend eksternal digunakan. */
  public readStackImage(address: bigint, length: number): Uint8Array | null {
    if (this.stackImage.size === 0 || !Number.isSafeInteger(length) || length < 0 ||
        address < this.stackBottom || address + BigInt(length) > this.stackTop) return null;
    const result = new Uint8Array(length);
    for (let i = 0; i < length; i++) {
      const value = this.stackImage.get(address + BigInt(i));
      if (value === undefined) return null;
      result[i] = value;
    }
    return result;
  }

  public isRspValid(rsp: bigint): boolean {
    return typeof rsp === 'bigint' && rsp >= this.stackBottom && rsp < this.stackTop &&
      rsp % 8n === 0n;
  }
}
