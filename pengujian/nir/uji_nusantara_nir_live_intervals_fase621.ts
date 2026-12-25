import assert from 'node:assert/strict';
import { NIRFunction } from '../../src/compiler/nir/function.js';
import { NIRBinaryInst, NIROpcode } from '../../src/compiler/nir/instruction.js';
import { NIRTypes } from '../../src/compiler/nir/type.js';
import { NIRReturnInst } from '../../src/compiler/nir/terminator.js';
import { rencanakanAlokasiNIR } from '../../src/compiler/targets/kernel/nusantara-nir-live-intervals.js';

const fn=new NIRFunction('tekanan_register',NIRTypes.i64(),Array.from({length:6},(_,i)=>({name:'p'+i,type:NIRTypes.i64()})));
const block=fn.createBasicBlock('masuk');
const values=[];
for(let i=0;i<9;i++){const inst=new NIRBinaryInst(NIROpcode.ADD,fn.parameters[i%6],fn.parameters[(i+1)%6],'nilai_'+i);block.addInstruction(inst);values.push(inst);}
let result=values[0];
for(let i=1;i<values.length;i++){const next=new NIRBinaryInst(NIROpcode.ADD,result,values[i],'gabung_'+i);block.addInstruction(next);result=next;}
block.setTerminator(new NIRReturnInst(result));
const plan=rencanakanAlokasiNIR(fn);
assert.equal(plan.register.size+plan.spill.length,plan.rentang.length);
assert.ok(plan.spill.length>0,'tekanan register harus menghasilkan spill');
assert.equal(plan.slotSpill.size,plan.spill.length);
assert.ok(plan.frame.ukuranFrame%16===0);
assert.equal(new Set([...plan.register.values()]).size,plan.register.size);
const bad=new NIRFunction('multi',NIRTypes.i64());bad.createBasicBlock('a');bad.createBasicBlock('b');
assert.throws(()=>rencanakanAlokasiNIR(bad),/satu basic block/u);
console.log('[LULUS] NIR live interval analysis, register assignment and deterministic spill slots.');
