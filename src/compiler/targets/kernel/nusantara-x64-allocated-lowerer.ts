/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 622 — lowering NIR i64 menggunakan hasil linear-scan dan slot spill.
 * Cakupan: satu basic block, ADD/SUB/MUL, tanpa call dan tanpa Phi.
 */
import { NIRConstantInt } from '../../nir/constant.js';
import { NIRFunction } from '../../nir/function.js';
import { NIRBinaryInst, NIROpcode } from '../../nir/instruction.js';
import { NIRReturnInst } from '../../nir/terminator.js';
import { NIRTypeKind } from '../../nir/type.js';
import { NIRValue } from '../../nir/value.js';
import { rencanakanAlokasiNIR } from './nusantara-nir-live-intervals.js';
import { EncodedInstruction, NusantaraX64Encoder, Register64 } from './nusantara-x64-encoder.js';

const ARGUMENT_REGISTERS: readonly Register64[] = [Register64.RDI, Register64.RSI, Register64.RDX, Register64.RCX, Register64.R8, Register64.R9];
const PRESERVED = new Set<Register64>([
  Register64.RBX, Register64.R12, Register64.R13, Register64.R14, Register64.R15,
]);

export interface HasilLoweringAlokasiX64 {
  readonly bytes: Uint8Array;
  readonly instructions: readonly EncodedInstruction[];
  readonly registerCount: number;
  readonly spillCount: number;
  readonly frameBytes: number;
  readonly abi: 'sysv-amd64';
}

/**
 * Lowerer sadar alokasi: operand spill dimuat dari stack, hasil spill disimpan
 * segera setelah operasi, dan register callee-saved dipulihkan sesuai ABI.
 */
export class NusantaraX64AllocatedLowerer {
  private readonly encoder = new NusantaraX64Encoder();

  public turunkanFungsi(fn: NIRFunction): HasilLoweringAlokasiX64 {
    if (fn.isDeclaration || fn.returnType.kind !== NIRTypeKind.INT64) {
      throw new Error('Lowerer alokasi hanya menerima definisi fungsi dengan hasil i64.');
    }
    if (fn.basicBlocks.length !== 1) throw new Error('Lowerer alokasi hanya mendukung satu basic block.');
    if (fn.parameters.length > ARGUMENT_REGISTERS.length) throw new Error('Maksimal enam parameter sesuai register argumen System V AMD64.');
    const block = fn.basicBlocks[0];
    if (block.phiNodes.length !== 0 || block.successors.length !== 0 ||
        !(block.terminator instanceof NIRReturnInst) || !block.terminator.returnValue) {
      throw new Error('Lowerer alokasi memerlukan satu blok tanpa Phi/cabang dan terminator ret bernilai.');
    }
    for (const parameter of fn.parameters) {
      if (parameter.type.kind !== NIRTypeKind.INT64) throw new Error('Semua parameter harus bertipe i64.');
    }
    for (const inst of block.instructions) {
      if (!(inst instanceof NIRBinaryInst) ||
          ![NIROpcode.ADD, NIROpcode.SUB, NIROpcode.MUL].includes(inst.opcode) ||
          inst.type.kind !== NIRTypeKind.INT64 || inst.lhs.type.kind !== NIRTypeKind.INT64 ||
          inst.rhs.type.kind !== NIRTypeKind.INT64) {
        throw new Error('Lowerer alokasi hanya mendukung ADD/SUB/MUL i64.');
      }
    }
    if (block.terminator.returnValue.type.kind !== NIRTypeKind.INT64) {
      throw new Error('Nilai return harus bertipe i64.');
    }

    const plan = rencanakanAlokasiNIR(fn);
    const saved = [...new Set([...plan.register.values()].filter(r => PRESERVED.has(r)))].sort((a,b)=>a-b);
    const output: EncodedInstruction[] = [];
    // Simpan register callee-saved sebelum memakai RBP sebagai basis slot spill.
    for (const register of saved) output.push(this.encoder.simpanRegister(register));
    output.push(this.encoder.simpanRegister(Register64.RBP));
    output.push(this.encoder.movRegisterTujuanDariSumber(Register64.RBP, Register64.RSP));
    if (plan.frame.ukuranFrame > 0) {
      output.push(this.encoder.kurangiImmediate(Register64.RSP, plan.frame.ukuranFrame));
    }
    // Pindahkan semua argumen sebelum instruksi badan dapat memakai scratch register.
    fn.parameters.forEach((parameter, index) => {
      const source = ARGUMENT_REGISTERS[index];
      if (source === undefined) throw new Error('Register argumen ABI tidak tersedia untuk parameter.');
      const destination = plan.register.get(parameter.id);
      if (destination !== undefined) output.push(this.encoder.movRegisterTujuanDariSumber(destination, source));
      else {
        const offset = plan.slotSpill.get(parameter.id);
        if (offset === undefined) throw new Error('Parameter tidak memiliki lokasi alokasi: ' + parameter.id);
        output.push(this.encoder.simpanKeStack(source, offset));
      }
    });

    const load = (value: NIRValue, target: Register64): void => {
      if (value instanceof NIRConstantInt) {
        output.push(this.encoder.movImmediate64(target, BigInt(value.value)));
        return;
      }
      const physical = plan.register.get(value.id);
      if (physical !== undefined) {
        output.push(this.encoder.movRegisterTujuanDariSumber(target, physical));
        return;
      }
      const offset = plan.slotSpill.get(value.id);
      if (offset === undefined) throw new Error('Nilai tidak memiliki register atau slot spill: ' + value.id);
      output.push(this.encoder.muatDariStack(target, offset));
    };

    for (const instruction of block.instructions) {
      if (!(instruction instanceof NIRBinaryInst)) throw new Error('Instruksi bukan operasi biner yang didukung.');
      const inst = instruction;
      load(inst.lhs, Register64.RAX);
      load(inst.rhs, Register64.RCX);
      if (inst.opcode === NIROpcode.ADD) output.push(this.encoder.tambahRegister(Register64.RAX, Register64.RCX));
      else if (inst.opcode === NIROpcode.SUB) output.push(this.encoder.kurangRegister(Register64.RAX, Register64.RCX));
      else output.push(this.encoder.kalikanRegister(Register64.RAX, Register64.RCX));

      const destination = plan.register.get(inst.id);
      if (destination !== undefined) {
        output.push(this.encoder.movRegisterTujuanDariSumber(destination, Register64.RAX));
      } else {
        const offset = plan.slotSpill.get(inst.id);
        if (offset === undefined) throw new Error('Hasil instruksi tidak memiliki lokasi alokasi: ' + inst.id);
        output.push(this.encoder.simpanKeStack(Register64.RAX, offset));
      }
    }

    load(block.terminator.returnValue, Register64.RAX);
    if (plan.frame.ukuranFrame > 0) {
      output.push(this.encoder.tambahImmediate(Register64.RSP, plan.frame.ukuranFrame));
    }
    output.push(this.encoder.pulihkanRegister(Register64.RBP));
    for (const register of [...saved].reverse()) output.push(this.encoder.pulihkanRegister(register));
    output.push(this.encoder.kembali());

    return Object.freeze({
      bytes: this.encoder.gabungkan(output),
      instructions: Object.freeze(output),
      registerCount: plan.register.size,
      spillCount: plan.spill.length,
      frameBytes: plan.frame.ukuranFrame,
      abi: 'sysv-amd64' as const,
    });
  }
}
