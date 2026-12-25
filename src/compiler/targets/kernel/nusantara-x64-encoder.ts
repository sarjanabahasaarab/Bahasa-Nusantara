/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 606 — Encoder instruksi x86-64 minimal milik backend NUSANTARA.
 *
 * Encoder ini sengaja hanya menyediakan subset instruksi integer yang
 * terdokumentasi. Ia tidak memanggil assembler host, LLVM, atau shell.
 */
export enum Register64 {
  RAX = 0, RCX = 1, RDX = 2, RBX = 3,
  RSP = 4, RBP = 5, RSI = 6, RDI = 7,
  R8 = 8, R9 = 9, R10 = 10, R11 = 11,
  R12 = 12, R13 = 13, R14 = 14, R15 = 15,
}

export interface EncodedInstruction {
  readonly mnemonic: string;
  readonly bytes: Uint8Array;
}

function cekRegister(register: Register64): void {
  if (!Number.isInteger(register) || register < 0 || register > 15) {
    throw new RangeError('Register x86-64 tidak valid.');
  }
}

function rentangSigned32(value: number): void {
  if (!Number.isInteger(value) || value < -0x8000_0000 || value > 0x7fff_ffff) {
    throw new RangeError('Operand immediate harus berupa bilangan signed 32-bit.');
  }
}

function littleEndian32(value: number): number[] {
  const n = value >>> 0;
  return [n & 0xff, (n >>> 8) & 0xff, (n >>> 16) & 0xff, (n >>> 24) & 0xff];
}

function rex(w: boolean, r: number, x: number, b: number): number {
  return 0x40 | (w ? 8 : 0) | (r ? 4 : 0) | (x ? 2 : 0) | b;
}

export class NusantaraX64Encoder {
  public movRegisterTujuanDariSumber(tujuan: Register64, sumber: Register64): EncodedInstruction {
    cekRegister(tujuan); cekRegister(sumber);
    const bytes = [
      rex(true, sumber >> 3, 0, tujuan >> 3),
      0x89,
      0xc0 | ((sumber & 7) << 3) | (tujuan & 7),
    ];
    return Object.freeze({ mnemonic: 'mov', bytes: Uint8Array.from(bytes) });
  }

  public tambahImmediate(register: Register64, nilai: number): EncodedInstruction {
    cekRegister(register); rentangSigned32(nilai);
    const bytes = [
      rex(true, 0, 0, register >> 3),
      0x81,
      0xc0 | (register & 7),
      ...littleEndian32(nilai),
    ];
    return Object.freeze({ mnemonic: 'add', bytes: Uint8Array.from(bytes) });
  }

  public kurangiImmediate(register: Register64, nilai: number): EncodedInstruction {
    cekRegister(register); rentangSigned32(nilai);
    const bytes = [
      rex(true, 0, 0, register >> 3),
      0x81,
      0xe8 | (register & 7),
      ...littleEndian32(nilai),
    ];
    return Object.freeze({ mnemonic: 'sub', bytes: Uint8Array.from(bytes) });
  }

  public kalikanRegister(tujuan: Register64, sumber: Register64): EncodedInstruction {
    cekRegister(tujuan); cekRegister(sumber);
    const bytes = [
      rex(true, tujuan >> 3, 0, sumber >> 3),
      0x0f, 0xaf,
      0xc0 | ((tujuan & 7) << 3) | (sumber & 7),
    ];
    return Object.freeze({ mnemonic: 'imul', bytes: Uint8Array.from(bytes) });
  }

  public movImmediate64(register: Register64, nilai: bigint): EncodedInstruction {
    cekRegister(register);
    if (nilai < -(1n << 63n) || nilai > (1n << 64n) - 1n) {
      throw new RangeError('Operand immediate harus muat dalam 64-bit.');
    }
    let n = BigInt.asUintN(64, nilai);
    const bytes = [rex(true, 0, 0, register >> 3), 0xb8 | (register & 7)];
    for (let i = 0; i < 8; i++) { bytes.push(Number(n & 0xffn)); n >>= 8n; }
    return Object.freeze({ mnemonic: 'mov', bytes: Uint8Array.from(bytes) });
  }

  public tambahRegister(tujuan: Register64, sumber: Register64): EncodedInstruction {
    cekRegister(tujuan); cekRegister(sumber);
    return Object.freeze({ mnemonic: 'add', bytes: Uint8Array.from([
      rex(true, sumber >> 3, 0, tujuan >> 3), 0x01,
      0xc0 | ((sumber & 7) << 3) | (tujuan & 7),
    ]) });
  }

  public kurangRegister(tujuan: Register64, sumber: Register64): EncodedInstruction {
    cekRegister(tujuan); cekRegister(sumber);
    return Object.freeze({ mnemonic: 'sub', bytes: Uint8Array.from([
      rex(true, sumber >> 3, 0, tujuan >> 3), 0x29,
      0xc0 | ((sumber & 7) << 3) | (tujuan & 7),
    ]) });
  }

  public simpanRegister(register: Register64): EncodedInstruction {
    cekRegister(register);
    return Object.freeze({ mnemonic: 'push', bytes: Uint8Array.from([
      ...(register >= 8 ? [0x41] : []), 0x50 | (register & 7),
    ]) });
  }

  public pulihkanRegister(register: Register64): EncodedInstruction {
    cekRegister(register);
    return Object.freeze({ mnemonic: 'pop', bytes: Uint8Array.from([
      ...(register >= 8 ? [0x41] : []), 0x58 | (register & 7),
    ]) });
  }

  public simpanKeStack(register: Register64, offsetRbp: number): EncodedInstruction {
    cekRegister(register);
    if (!Number.isSafeInteger(offsetRbp) || offsetRbp >= 0 || offsetRbp < -0x80000000) {
      throw new RangeError('Offset stack harus negatif dan muat signed 32-bit.');
    }
    const d = offsetRbp >>> 0;
    return Object.freeze({ mnemonic: 'mov [rbp+disp32], reg', bytes: Uint8Array.from([
      rex(true, register >> 3, 0, 0), 0x89, 0x85 | ((register & 7) << 3),
      d & 255, (d >>> 8) & 255, (d >>> 16) & 255, (d >>> 24) & 255,
    ]) });
  }

  public muatDariStack(register: Register64, offsetRbp: number): EncodedInstruction {
    cekRegister(register);
    if (!Number.isSafeInteger(offsetRbp) || offsetRbp >= 0 || offsetRbp < -0x80000000) {
      throw new RangeError('Offset stack harus negatif dan muat signed 32-bit.');
    }
    const d = offsetRbp >>> 0;
    return Object.freeze({ mnemonic: 'mov reg, [rbp+disp32]', bytes: Uint8Array.from([
      rex(true, register >> 3, 0, 0), 0x8b, 0x85 | ((register & 7) << 3),
      d & 255, (d >>> 8) & 255, (d >>> 16) & 255, (d >>> 24) & 255,
    ]) });
  }

  public kembali(): EncodedInstruction {
    return Object.freeze({ mnemonic: 'ret', bytes: Uint8Array.from([0xc3]) });
  }

  public gabungkan(instructions: readonly EncodedInstruction[]): Uint8Array {
    const panjang = instructions.reduce((total, item) => total + item.bytes.length, 0);
    const hasil = new Uint8Array(panjang);
    let offset = 0;
    for (const item of instructions) {
      hasil.set(item.bytes, offset);
      offset += item.bytes.length;
    }
    return hasil;
  }
}
