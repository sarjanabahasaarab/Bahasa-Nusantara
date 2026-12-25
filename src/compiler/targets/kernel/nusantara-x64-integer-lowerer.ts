/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 607 — lowering subset NIR integer straight-line ke x86-64.
 *
 * Kontrak fungsi: System V AMD64, nilai i64, satu basic block, tanpa call.
 * Hanya ADD/SUB/MUL dan RET didukung. Bentuk lain ditolak secara eksplisit.
 */
import { NIRConstantInt } from '../../nir/constant.js';
import { NIRBasicBlock } from '../../nir/basic-block.js';
import { NIRFunction } from '../../nir/function.js';
import { NIRBinaryInst, NIROpcode } from '../../nir/instruction.js';
import { NIRReturnInst } from '../../nir/terminator.js';
import { NIRTypeKind } from '../../nir/type.js';
import { NIRValue } from '../../nir/value.js';
import { EncodedInstruction, NusantaraX64Encoder, Register64 } from './nusantara-x64-encoder.js';

export interface X64LoweringResult {
  readonly bytes: Uint8Array;
  readonly instructions: readonly EncodedInstruction[];
  readonly abi: 'sysv-amd64';
}

const ARGUMENT_REGISTERS = [
  Register64.RDI, Register64.RSI, Register64.RDX,
  Register64.RCX, Register64.R8, Register64.R9,
] as const;
const VALUE_REGISTERS = [
  Register64.RBX, Register64.R12, Register64.R13,
  Register64.R14, Register64.R15, Register64.R10, Register64.R11,
] as const;
const PRESERVED_REGISTERS = new Set<Register64>([
  Register64.RBX, Register64.R12, Register64.R13, Register64.R14, Register64.R15,
]);

export class NusantaraX64IntegerLowerer {
  private readonly encoder = new NusantaraX64Encoder();

  public turunkanFungsi(fn: NIRFunction): X64LoweringResult {
    if (fn.isDeclaration) throw new Error('Deklarasi fungsi tidak dapat diturunkan menjadi kode.');
    if (!fn.returnType.isInteger() || fn.returnType.kind !== NIRTypeKind.INT64) {
      throw new Error('Phase 607 hanya mendukung fungsi dengan hasil i64.');
    }
    if (fn.basicBlocks.length !== 1) {
      throw new Error('Phase 607 hanya mendukung fungsi satu blok dasar tanpa percabangan.');
    }
    if (fn.parameters.length > ARGUMENT_REGISTERS.length) {
      throw new Error('Jumlah parameter melampaui enam register argumen System V AMD64.');
    }

    const block: NIRBasicBlock = fn.basicBlocks[0];
    if (block.phiNodes.length !== 0 || block.successors.length !== 0) {
      throw new Error('Phi dan alur kontrol bercabang belum didukung Phase 607.');
    }
    if (!(block.terminator instanceof NIRReturnInst) || !block.terminator.returnValue) {
      throw new Error('Fungsi harus berakhir dengan ret i64.');
    }

    const instructions: EncodedInstruction[] = [];
    const lokasiNilai = new Map<NIRValue, Register64>();
    let registerIndex = 0;
    const alokasi = (): Register64 => {
      const register = VALUE_REGISTERS[registerIndex++];
      if (register === undefined) {
        throw new Error('Tekanan register melebihi kapasitas Phase 607 (tujuh nilai hidup).');
      }
      return register;
    };

    for (let i = 0; i < fn.parameters.length; i++) {
      const parameter = fn.parameters[i];
      if (parameter.type.kind !== NIRTypeKind.INT64) throw new Error('Semua parameter Phase 607 harus bertipe i64.');
      const tujuan = alokasi();
      lokasiNilai.set(parameter, tujuan);
      instructions.push(this.encoder.movRegisterTujuanDariSumber(tujuan, ARGUMENT_REGISTERS[i]));
    }

    const ambilKeRegister = (value: NIRValue, tujuan: Register64): void => {
      if (value instanceof NIRConstantInt) {
        const angka = BigInt(value.value);
        instructions.push(this.encoder.movImmediate64(tujuan, angka));
        return;
      }
      const sumber = lokasiNilai.get(value);
      if (sumber === undefined) throw new Error(`Operand '${value.id}' belum memiliki lokasi register.`);
      instructions.push(this.encoder.movRegisterTujuanDariSumber(tujuan, sumber));
    };

    for (const inst of block.instructions) {
      if (!(inst instanceof NIRBinaryInst) ||
          ![NIROpcode.ADD, NIROpcode.SUB, NIROpcode.MUL].includes(inst.opcode)) {
        throw new Error(`Instruksi NIR '${inst.opcode}' belum didukung Phase 607.`);
      }
      if (inst.type.kind !== NIRTypeKind.INT64 || inst.lhs.type.kind !== NIRTypeKind.INT64 || inst.rhs.type.kind !== NIRTypeKind.INT64) {
        throw new Error('Operasi aritmetika Phase 607 hanya mendukung i64.');
      }
      const hasil = alokasi();
      ambilKeRegister(inst.lhs, Register64.RAX);
      ambilKeRegister(inst.rhs, Register64.RCX);
      if (inst.opcode === NIROpcode.ADD) {
        instructions.push(this.encoder.tambahRegister(Register64.RAX, Register64.RCX));
      } else if (inst.opcode === NIROpcode.SUB) {
        instructions.push(this.encoder.kurangRegister(Register64.RAX, Register64.RCX));
      } else {
        instructions.push(this.encoder.kalikanRegister(Register64.RAX, Register64.RCX));
      }
      instructions.push(this.encoder.movRegisterTujuanDariSumber(hasil, Register64.RAX));
      lokasiNilai.set(inst, hasil);
    }

    const returnValue = block.terminator.returnValue;
    if (returnValue.type.kind !== NIRTypeKind.INT64) throw new Error('Nilai kembali harus bertipe i64.');
    ambilKeRegister(returnValue, Register64.RAX);

    const registersToSave = VALUE_REGISTERS.slice(0, registerIndex)
      .filter(register => PRESERVED_REGISTERS.has(register));
    const prologue = registersToSave.map(register => this.encoder.simpanRegister(register));
    const epilogue = [...registersToSave].reverse().map(register => this.encoder.pulihkanRegister(register));
    const all = [...prologue, ...instructions, ...epilogue, this.encoder.kembali()];
    return Object.freeze({
      bytes: this.encoder.gabungkan(all),
      instructions: Object.freeze(all),
      abi: 'sysv-amd64' as const,
    });
  }
}
