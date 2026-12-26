/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - ELF64 User Mode Application Loader
 * Target Milestone: Phase 50 (v0.50.0)
 */

import { AddressSpace, UserRegionType } from '../memory/address-space';
import { PagePermissions, PAGE_SIZE } from '../memory/types';
import { KernelABI } from '../abi/kernel-abi';
import { rencanakanPemuatanELF64 } from './elf64-load-preflight';

export interface ELFProgramHeader {
  type: number;       // p_type (PT_LOAD = 1)
  flags: number;      // p_flags (PF_X=1, PF_W=2, PF_R=4)
  offset: bigint;     // p_offset
  vaddr: bigint;      // p_vaddr
  paddr: bigint;      // p_paddr
  filesz: bigint;     // p_filesz
  memsz: bigint;      // p_memsz
  align: bigint;      // p_align
}

export interface LoadedUserProgram {
  entryPoint: bigint;
  segmentCount: number;
  totalMappedBytes: number;
  dataBase?: bigint;
  bssBase?: bigint;
  bssSizeBytes?: number;
}

export class ELF64UserLoader {
  // ELF Constants
  public static readonly ELF_MAGIC = 0x464C457F; // \x7FELF
  public static readonly ELFCLASS64 = 2;
  public static readonly ELFDATA2LSB = 1;
  public static readonly EM_X86_64 = 0x3E;
  public static readonly ET_EXEC = 2;
  public static readonly ET_DYN = 3;
  public static readonly PT_LOAD = 1;

  public static readonly PF_X = 1;
  public static readonly PF_W = 2;
  public static readonly PF_R = 4;

  /**
   * Memvalidasi dan memuat biner ELF64 pengguna ke dalam AddressSpace proses yang terisolasi.
   */
  public static load(
    elfBytes: Uint8Array,
    addressSpace: AddressSpace
  ): { success: boolean; program?: LoadedUserProgram; error?: string } {
    // Validasi seluruh berkas terlebih dahulu agar berkas cacat tidak meninggalkan
    // pemetaan parsial di AddressSpace. ET_DYN ditolak sampai relokasi/ASLR tersedia.
    const preflight = rencanakanPemuatanELF64(elfBytes);
    if (!preflight.valid) {
      return { success: false, error: preflight.pesan ?? 'Preflight ELF64 gagal.' };
    }

    if (elfBytes.length < 64) {
      return { success: false, error: 'Ukuran berkas ELF terlalu kecil (< 64 bytes)' };
    }

    const view = new DataView(elfBytes.buffer, elfBytes.byteOffset, elfBytes.byteLength);

    // 1. Validasi Magic Header (\x7FELF)
    const magic = view.getUint32(0, true);
    if (magic !== this.ELF_MAGIC) {
      return { success: false, error: `Magic ELF tidak sah: 0x${magic.toString(16)}` };
    }

    // 2. Validasi Kelas 64-bit dan Endianness
    const elfClass = elfBytes[4];
    if (elfClass !== this.ELFCLASS64) {
      return { success: false, error: `Hanya ELF 64-bit yang didukung (ditemukan class: ${elfClass})` };
    }

    const endianness = elfBytes[5];
    if (endianness !== this.ELFDATA2LSB) {
      return { success: false, error: 'Hanya Little-Endian yang didukung pada x86_64' };
    }

    // 3. Validasi Tipe Berkas (ET_EXEC atau ET_DYN)
    const eType = view.getUint16(16, true);
    if (eType !== this.ET_EXEC && eType !== this.ET_DYN) {
      return { success: false, error: `Tipe berkas ELF tidak didukung (e_type: ${eType})` };
    }

    // 4. Validasi Arsitektur Mesin (x86_64)
    const machine = view.getUint16(18, true);
    if (machine !== this.EM_X86_64) {
      return { success: false, error: `Arsitektur mesin tidak sah (e_machine: ${machine})` };
    }

    // 5. Validasi Entry Point (Harus berada di ruang pengguna kanonikal)
    const entryPoint = view.getBigUint64(24, true);
    if (!KernelABI.isUserPointer(entryPoint) || entryPoint < KernelABI.MEMORY_LAYOUT.userSpaceStart) {
      return {
        success: false,
        error: `Entry point di luar batas aman ruang pengguna: 0x${entryPoint.toString(16)}`,
      };
    }

    // 6. Baca Program Headers
    const phoff = Number(view.getBigUint64(32, true));
    const phentsize = view.getUint16(54, true);
    const phnum = view.getUint16(56, true);

    if (phentsize < 56 || phoff + phnum * phentsize > elfBytes.length) {
      return { success: false, error: 'Tabel Program Header berada di luar batas biner ELF' };
    }

    let loadedSegments = 0;
    let totalMappedBytes = 0;
    let bssBase: bigint | undefined;
    let bssSize = 0;

    for (let i = 0; i < phnum; i++) {
      const phOffset = phoff + i * phentsize;
      const pType = view.getUint32(phOffset + 0, true);
      const pFlags = view.getUint32(phOffset + 4, true);
      const pFileOffset = view.getBigUint64(phOffset + 8, true);
      const pVaddr = view.getBigUint64(phOffset + 16, true);
      const pFilesz = view.getBigUint64(phOffset + 32, true);
      const pMemsz = view.getBigUint64(phOffset + 40, true);
      const pAlign = view.getBigUint64(phOffset + 48, true);

      // Hanya proses segmen PT_LOAD
      if (pType !== this.PT_LOAD) {
        continue;
      }

      // Validasi keamanan: segmen tidak boleh menyentuh memori kernel atau halaman NULL
      if (!KernelABI.isUserPointer(pVaddr) || pVaddr < KernelABI.MEMORY_LAYOUT.userSpaceStart) {
        return {
          success: false,
          error: `Segmen PT_LOAD #${i} menargetkan alamat terlarang: 0x${pVaddr.toString(16)}`,
        };
      }

      const segmentEnd = pVaddr + pMemsz;
      // Cek integer overflow
      if (segmentEnd < pVaddr) {
        return {
          success: false,
          error: `Integer overflow terdeteksi pada batas segmen #${i}: p_vaddr + p_memsz`,
        };
      }

      if (!KernelABI.isUserPointer(segmentEnd)) {
        return {
          success: false,
          error: `Segmen PT_LOAD #${i} melintasi batas ruang pengguna: 0x${segmentEnd.toString(16)}`,
        };
      }

      // Validasi batas ukuran berkas biner
      if (pFileOffset + pFilesz > BigInt(elfBytes.length)) {
        return {
          success: false,
          error: `Segmen PT_LOAD #${i} offset berkas (${pFileOffset} + ${pFilesz}) melebihi ukuran biner (${elfBytes.length})`,
        };
      }

      if (pFilesz > pMemsz) {
        return {
          success: false,
          error: `p_filesz (${pFilesz}) lebih besar daripada p_memsz (${pMemsz}) pada segmen #${i}`,
        };
      }

      // Validasi Alignment (p_align harus kelipatan dua dan valid)
      if (pAlign > 1n) {
        if ((pAlign & (pAlign - 1n)) !== 0n) {
          return {
            success: false,
            error: `p_align (${pAlign}) bukan merupakan perpangkatan 2 pada segmen #${i}`,
          };
        }
      }

      // Penegakan Prinsip Keamanan W^X (Write XOR Execute):
      // Segmen pengguna tidak diizinkan memiliki izin tulis dan eksekusi secara simultan
      if ((pFlags & this.PF_W) !== 0 && (pFlags & this.PF_X) !== 0) {
        return {
          success: false,
          error: `Pelanggaran W^X pada segmen #${i}: segmen tidak boleh sekaligus Writable dan Executable`,
        };
      }

      // Deteksi Tumpang Tindih Segmen (Segment Overlap):
      for (const existing of addressSpace.getAllRegions()) {
        const existStart = existing.virtualAddress;
        const existEnd = existStart + BigInt(existing.sizeBytes);
        if (pVaddr < existEnd && segmentEnd > existStart) {
          return {
            success: false,
            error: `Tumpang tindih segmen terdeteksi antara segmen #${i} (0x${pVaddr.toString(16)}) dan region ${existing.id} (0x${existStart.toString(16)})`,
          };
        }
      }

      // Konversi p_flags (PF_R, PF_W, PF_X) ke PagePermissions
      let perms: PagePermissions = PagePermissions.USER;
      if ((pFlags & this.PF_R) !== 0) perms |= PagePermissions.READ;
      if ((pFlags & this.PF_W) !== 0) perms |= PagePermissions.WRITE;
      if ((pFlags & this.PF_X) !== 0) perms |= PagePermissions.EXECUTE;

      // Petakan halaman virtual segmen ke address space proses
      const startPage = pVaddr & ~BigInt(PAGE_SIZE - 1);
      const endPage = (segmentEnd + BigInt(PAGE_SIZE - 1)) & ~BigInt(PAGE_SIZE - 1);

      for (let page = startPage; page < endPage; page += BigInt(PAGE_SIZE)) {
        addressSpace.allocateAndMapUserPage(page, perms);
        totalMappedBytes += PAGE_SIZE;
      }

      // Tangani segmen BSS jika memsz > filesz
      if (pMemsz > pFilesz) {
        bssBase = pVaddr + pFilesz;
        bssSize = Number(pMemsz - pFilesz);
      }

      // Daftarkan ke region memori proses
      const isExec = (pFlags & this.PF_X) !== 0;
      const isWrite = (pFlags & this.PF_W) !== 0;
      const regionType = isExec
        ? UserRegionType.TEXT
        : isWrite
        ? UserRegionType.DATA
        : UserRegionType.RODATA;

      addressSpace.addRegion({
        id: `elf_seg_${i}`,
        type: regionType,
        virtualAddress: pVaddr,
        sizeBytes: Number(pMemsz),
        permissions: perms,
        isShared: false,
        name: `PT_LOAD_${regionType}`,
      });

      loadedSegments++;
    }

    if (loadedSegments === 0) {
      return { success: false, error: 'Tidak ditemukan segmen PT_LOAD yang valid dalam berkas ELF' };
    }

    return {
      success: true,
      program: {
        entryPoint,
        segmentCount: loadedSegments,
        totalMappedBytes,
        bssBase,
        bssSizeBytes: bssSize,
      },
    };
  }

  /**
   * Fully populate an ELF image using a kernel-supplied physical-memory writer.
   * The callback must write to the actual physical frame backing the address space.
   * Every allocated page is zeroed before file bytes are copied, so BSS is zero-filled.
   * Any allocation or write failure rolls back all pages and regions created here.
   */
  public static loadAndPopulate(
    elfBytes: Uint8Array,
    addressSpace: AddressSpace,
    writePhysical: (physicalAddress: bigint, data: Uint8Array) => boolean,
  ): { success: boolean; program?: LoadedUserProgram; error?: string } {
    if (typeof writePhysical !== 'function') {
      return { success: false, error: 'Backend penulisan memori fisik wajib tersedia.' };
    }
    // Snapshot the untrusted image before invoking a caller-provided memory backend.
    const image = new Uint8Array(elfBytes);
    const checked = rencanakanPemuatanELF64(image);
    if (!checked.valid || !checked.rencana) {
      return { success: false, error: checked.pesan ?? 'Preflight ELF64 gagal.' };
    }
    if (checked.rencana.totalMemori > 64n * 1024n * 1024n) {
      return { success: false, error: 'Ukuran image ELF melebihi batas loader 64 MiB.' };
    }
    const view = new DataView(image.buffer, image.byteOffset, image.byteLength);
    const phoff = Number(view.getBigUint64(32, true));
    const phentsize = view.getUint16(54, true);
    const phnum = view.getUint16(56, true);
    const pages: bigint[] = [];
    const regionIds: string[] = [];
    const pagePermissions = new Map<bigint, PagePermissions>();
    const pageOwner = new Map<bigint, number>();
    const fail = (error: string) => {
      for (const id of regionIds) addressSpace.removeRegion(id);
      for (const page of pages.reverse()) addressSpace.unmapPage(page, true);
      return { success: false, error };
    };
    try {
      for (let i = 0; i < phnum; i++) {
        const offset = phoff + i * phentsize;
        if (view.getUint32(offset, true) !== this.PT_LOAD) continue;
        const flags = view.getUint32(offset + 4, true);
        const vaddr = view.getBigUint64(offset + 16, true);
        const filesz = view.getBigUint64(offset + 32, true);
        const memsz = view.getBigUint64(offset + 40, true);
        const start = vaddr & ~BigInt(PAGE_SIZE - 1);
        const end = (vaddr + memsz + BigInt(PAGE_SIZE - 1)) & ~BigInt(PAGE_SIZE - 1);
        if (addressSpace.getRegion(`elf_loaded_seg_${i}`)) {
          return fail(`ID region ELF elf_loaded_seg_${i} sudah digunakan.`);
        }
        for (const existing of addressSpace.getAllRegions()) {
          const existingEnd = existing.virtualAddress + BigInt(existing.sizeBytes);
          if (vaddr < existingEnd && existing.virtualAddress < vaddr + memsz) {
            return fail(`Region target ELF #${i} bertumpang tindih dengan ${existing.id}.`);
          }
        }
        let permissions: PagePermissions = PagePermissions.USER;
        if ((flags & this.PF_R) !== 0) permissions |= PagePermissions.READ;
        if ((flags & this.PF_W) !== 0) permissions |= PagePermissions.WRITE;
        if ((flags & this.PF_X) !== 0) permissions |= PagePermissions.EXECUTE;
        for (let page = start; page < end; page += BigInt(PAGE_SIZE)) {
          if (pageOwner.has(page)) return fail(`Segmen ELF berbagi halaman virtual 0x${page.toString(16)}; layout halaman ambigu ditolak.`);
          if (addressSpace.translate(page) !== null) return fail(`Halaman target 0x${page.toString(16)} sudah terpetakan.`);
          pageOwner.set(page, i);
          pagePermissions.set(page, permissions);
        }
        if (filesz > 0n && vaddr + filesz > vaddr + memsz) return fail(`Rentang file segmen #${i} tidak valid.`);
      }

      // Reserve/map every page first. No user-visible region is published yet.
      for (const [page, permissions] of pagePermissions) {
        const physical = addressSpace.allocateAndMapUserPage(page, permissions);
        if (physical === null) return fail('Alokasi frame fisik gagal; seluruh pemetaan transaksi dibatalkan.');
        pages.push(page);
      }

      // Clear full pages first; this initializes BSS and avoids exposing stale RAM.
      const zeroPage = new Uint8Array(PAGE_SIZE);
      for (const page of pages) {
        const physical = addressSpace.translate(page);
        if (physical === null || !writePhysical(physical, zeroPage)) {
          return fail('Gagal mengosongkan halaman fisik; transaksi ELF dibatalkan.');
        }
      }

      // Copy each PT_LOAD file range to its exact in-page offset.
      for (let i = 0; i < phnum; i++) {
        const offset = phoff + i * phentsize;
        if (view.getUint32(offset, true) !== this.PT_LOAD) continue;
        const fileOffset = view.getBigUint64(offset + 8, true);
        const vaddr = view.getBigUint64(offset + 16, true);
        const filesz = view.getBigUint64(offset + 32, true);
        let copied = 0n;
        while (copied < filesz) {
          const current = vaddr + copied;
          const page = current & ~BigInt(PAGE_SIZE - 1);
          const pageOffset = Number(current - page);
          const chunk = Number(filesz - copied > BigInt(PAGE_SIZE - pageOffset)
            ? BigInt(PAGE_SIZE - pageOffset) : filesz - copied);
          const physical = addressSpace.translate(current);
          if (physical === null || !writePhysical(physical,
            image.slice(Number(fileOffset + copied), Number(fileOffset + copied) + chunk))) {
            return fail(`Gagal menyalin isi segmen ELF #${i}; transaksi dibatalkan.`);
          }
          copied += BigInt(chunk);
        }
      }

      let segmentCount = 0;
      const totalMappedBytes = pages.length * PAGE_SIZE;
      let bssBase: bigint | undefined;
      let bssSizeBytes: number | undefined;
      for (let i = 0; i < phnum; i++) {
        const offset = phoff + i * phentsize;
        if (view.getUint32(offset, true) !== this.PT_LOAD) continue;
        const flags = view.getUint32(offset + 4, true);
        const vaddr = view.getBigUint64(offset + 16, true);
        const filesz = view.getBigUint64(offset + 32, true);
        const memsz = view.getBigUint64(offset + 40, true);
        const isExec = (flags & this.PF_X) !== 0;
        const isWrite = (flags & this.PF_W) !== 0;
        const permissions = pagePermissions.get(vaddr & ~BigInt(PAGE_SIZE - 1))!;
        const regionType = isExec ? UserRegionType.TEXT : isWrite ? UserRegionType.DATA : UserRegionType.RODATA;
        const id = `elf_loaded_seg_${i}`;
        addressSpace.addRegion({ id, type: regionType, virtualAddress: vaddr,
          sizeBytes: Number(memsz), permissions, isShared: false, name: `PT_LOAD_${regionType}` });
        regionIds.push(id);
        if (memsz > filesz) { bssBase = vaddr + filesz; bssSizeBytes = Number(memsz - filesz); }
        segmentCount++;
      }
      return { success: true, program: { entryPoint: checked.rencana.entryPoint,
        segmentCount, totalMappedBytes, bssBase, bssSizeBytes } };
    } catch (error) {
      return fail(error instanceof Error ? error.message : 'Kesalahan backend saat memuat ELF.');
    }
  }

}
