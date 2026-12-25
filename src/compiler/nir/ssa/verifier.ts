/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA INTERMEDIATE REPRESENTATION (NIR) - Verifikator Bentuk SSA
 * Target Milestone: Phase 43 (v0.43.0)
 */

import { NIRBasicBlock } from '../basic-block';
import { ControlFlowGraph } from '../cfg/control-flow-graph';
import { DominatorTree } from '../cfg/dominator';
import { NIRFunction } from '../function';
import { NIRInstruction, NIRPhiInst } from '../instruction';
import { NIRParameter, NIRValueKind } from '../value';
import { PhiHelper } from './phi';

export interface SSAVerificationResult {
  valid: boolean;
  errors: string[];
}

export class SSAVerifier {
  constructor(public readonly fn: NIRFunction) {}

  public verify(): SSAVerificationResult {
    const errors: string[] = [];
    const definedValues = new Set<string>();
    const cfg = new ControlFlowGraph(this.fn);
    const domTree = new DominatorTree(cfg);

    // 1. Periksa parameter fungsi
    for (const param of this.fn.parameters) {
      if (definedValues.has(param.id)) {
        errors.push(`Definisi ganda SSA pada parameter '${param.id}'`);
      }
      definedValues.add(param.id);
    }

    // 2. Kumpulkan semua nilai terdefinisi, posisi instruksi, dan periksa keunikan.
    const instructionPositions = new Map<NIRInstruction, { block: NIRBasicBlock; index: number }>();
    for (const bb of this.fn.basicBlocks) {
      const instructions = bb.getAllInstructions();
      for (let index = 0; index < instructions.length; index++) {
        const inst = instructions[index];
        instructionPositions.set(inst, { block: bb, index });
        if (!inst.type.isVoid()) {
          if (definedValues.has(inst.id)) {
            errors.push(`Definisi ganda SSA pada instruksi '${inst.id}' di blok '${bb.label}'`);
          }
          definedValues.add(inst.id);
        }
      }
    }

    // 3. Periksa aturan Phi Node dan Dominance
    for (const bb of this.fn.basicBlocks) {
      // a. Phi node harus berada di bagian terdepan blok
      let seenNonPhi = false;
      for (const inst of bb.getAllInstructions()) {
        if (inst instanceof NIRPhiInst) {
          if (seenNonPhi) {
            errors.push(`Instruksi Phi '${inst.id}' muncul setelah instruksi non-phi di blok '${bb.label}'`);
          }

          // b. Setiap predecessor harus muncul tepat satu kali dan setiap nilai
          // incoming harus tersedia pada tepi kontrol yang memasuki blok Phi.
          const preds = bb.predecessors;
          const incomingBlocks = new Set<NIRBasicBlock>();
          for (const inc of inst.incoming) {
            if (!preds.includes(inc.block)) {
              errors.push(
                `Phi node '${inst.id}' memiliki incoming block '${inc.block ? inc.block.label : 'null'}' yang bukan predecessor dari '${bb.label}'`
              );
              continue;
            }
            if (incomingBlocks.has(inc.block)) {
              errors.push(`Phi node '${inst.id}' memiliki incoming ganda dari blok '${inc.block.label}'`);
            }
            incomingBlocks.add(inc.block);

            if (inc.value.kind === NIRValueKind.INSTRUCTION) {
              const definition = inc.value as NIRInstruction;
              const position = instructionPositions.get(definition);
              if (!position) {
                errors.push(`Nilai '${definition.id}' pada Phi '${inst.id}' tidak memiliki definisi dalam fungsi`);
              } else if (position.block === inc.block) {
                const edgeTerminatorIndex = inc.block.getAllInstructions().length - 1;
                if (position.index >= edgeTerminatorIndex) {
                  errors.push(`Definisi '${definition.id}' tidak tersedia sebelum tepi masuk Phi '${inst.id}' dari blok '${inc.block.label}'`);
                }
              } else if (!domTree.dominates(position.block, inc.block)) {
                errors.push(`Definisi '${definition.id}' tidak mendominasi predecessor '${inc.block.label}' pada Phi '${inst.id}'`);
              }
            }
          }

          for (const pred of preds) {
            if (!incomingBlocks.has(pred)) {
              errors.push(
                `Phi node '${inst.id}' di blok '${bb.label}' kehilangan nilai incoming untuk predecessor '${pred.label}'`
              );
            }
          }
        } else {
          seenNonPhi = true;
        }

        // c. Aturan Dominansi untuk penggunaan operand non-phi
        if (!(inst instanceof NIRPhiInst)) {
          const ops = inst.getOperands();
          for (const op of ops) {
            if (op.kind === NIRValueKind.INSTRUCTION) {
              // Callee async.start adalah simbol fungsi, bukan definisi lokal.
              if (inst.opcode === 'async.start' && inst.getOperands()[0] === op &&
                  op.constructor.name === 'NIRFunction') {
                continue;
              }
              const defInst = op as NIRInstruction;
              const defBlock = defInst.parent;
              const position = instructionPositions.get(defInst);
              if (!position) {
                errors.push(`Pelanggaran SSA: Definisi '${defInst.id}' tidak terdaftar dalam fungsi '${this.fn.name}'`);
              } else if (defBlock === bb) {
                const usePosition = instructionPositions.get(inst)!;
                if (position.index >= usePosition.index) {
                  errors.push(`Pelanggaran SSA: Definisi '${defInst.id}' tidak mendahului penggunaannya di blok '${bb.label}'`);
                }
              } else if (defBlock && !domTree.dominates(defBlock, bb)) {
                errors.push(
                  `Pelanggaran SSA: Definisi '${defInst.id}' di blok '${defBlock.label}' tidak mendominasi penggunaan di blok '${bb.label}'`
                );
              }
            }
          }
        }
      }
    }

    return {
      valid: errors.length === 0,
      errors,
    };
  }
}
