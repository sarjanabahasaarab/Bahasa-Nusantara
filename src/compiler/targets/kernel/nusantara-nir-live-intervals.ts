import { NIRFunction } from '../../nir/function.js';
import { NIRInstruction } from '../../nir/instruction.js';
import { NIRConstantInt } from '../../nir/constant.js';
import { NIRTypeKind } from '../../nir/type.js';
import { NIRValue } from '../../nir/value.js';
import { alokasikanRegisterLinearScan, RentangHidup } from './nusantara-linear-scan-allocator.js';
import { Register64 } from './nusantara-x64-encoder.js';
import { rencanakanStackFrame, RencanaStackFrame } from './nusantara-x64-stack-frame.js';

const REGISTER_NILAI:readonly Register64[]=[Register64.RBX,Register64.R12,Register64.R13,Register64.R14,Register64.R15,Register64.R10,Register64.R11];
export interface RencanaAlokasiNIR {
 readonly rentang:readonly RentangHidup[];
 readonly register:ReadonlyMap<string,Register64>;
 readonly spill:readonly string[];
 readonly slotSpill:ReadonlyMap<string,number>;
 readonly frame:RencanaStackFrame;
}
/** Mengubah definisi/pemakaian NIR satu basic block menjadi interval linear scan dan slot spill. */
export function rencanakanAlokasiNIR(fn:NIRFunction):RencanaAlokasiNIR {
 if(fn.isDeclaration||fn.basicBlocks.length!==1)throw new Error('Perencana alokasi NIR hanya menerima fungsi definisi dengan satu basic block.');
 const block=fn.basicBlocks[0];
 if(block.phiNodes.length!==0||block.successors.length!==0)throw new Error('Phi dan control flow belum didukung perencana alokasi linear.');
 const definitions=new Map<NIRValue,{start:number,end:number}>();
 for(const p of fn.parameters){if(p.type.kind===NIRTypeKind.INT64)definitions.set(p,{start:0,end:0});}
 block.instructions.forEach((inst,index)=>{if(inst.type.kind===NIRTypeKind.INT64)definitions.set(inst,{start:index+1,end:index+1});});
 const scan=(inst:NIRInstruction,position:number):void=>{
  for(const operand of inst.getOperands()){
   if(operand instanceof NIRConstantInt)continue;
   const interval=definitions.get(operand);
   if(interval)interval.end=Math.max(interval.end,position);
   else if(operand.type.kind===NIRTypeKind.INT64)throw new Error('Operand NIR i64 tidak memiliki definisi lokal: '+operand.id);
  }
 };
 block.instructions.forEach((inst,index)=>scan(inst,index+1));
 if(block.terminator)scan(block.terminator,block.instructions.length+1);
 const rentang:RentangHidup[]=[];
 for(const [value,life] of definitions){if(life.end>=life.start)rentang.push({nilai:value.id,mulai:life.start,akhir:life.end});}
 const hasil=alokasikanRegisterLinearScan(rentang,REGISTER_NILAI.length);
 const register=new Map<string,Register64>();
 for(const [name,index] of hasil.register){const physical=REGISTER_NILAI[index];if(physical===undefined)throw new Error('Indeks register allocator di luar peta x86-64.');register.set(name,physical);}
 const spill=hasil.spill.map(x=>x.nilai);
 const frame=rencanakanStackFrame({ukuranLokal:0,jumlahSlotSpill:spill.length});
 const slotSpill=new Map<string,number>();
 frame.slot.filter(x=>x.jenis==='spill').forEach((slot,index)=>slotSpill.set(spill[index],slot.offsetRbp));
 return Object.freeze({rentang:Object.freeze(rentang),register,spill:Object.freeze(spill),slotSpill,frame});
}
