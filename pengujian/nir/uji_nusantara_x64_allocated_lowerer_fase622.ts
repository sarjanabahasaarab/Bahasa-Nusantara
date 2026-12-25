import assert from 'node:assert/strict';
import { NIRConstants } from '../../src/compiler/nir/constant.js';
import { NIRFunction } from '../../src/compiler/nir/function.js';
import { NIRBinaryInst, NIROpcode } from '../../src/compiler/nir/instruction.js';
import { NIRTypes } from '../../src/compiler/nir/type.js';
import { NIRReturnInst } from '../../src/compiler/nir/terminator.js';
import { NusantaraX64AllocatedLowerer } from '../../src/compiler/targets/kernel/nusantara-x64-allocated-lowerer.js';
import { PipelineNativeNusantara } from '../../src/compiler/targets/kernel/nusantara-native-pipeline.js';

const fn=new NIRFunction('agregasi_spill',NIRTypes.i64(),Array.from({length:6},(_,i)=>({name:'p'+i,type:NIRTypes.i64()})));
const block=fn.createBasicBlock('masuk');
const hasil:NIRBinaryInst[]=[];
for(let i=0;i<10;i++){
 const inst=new NIRBinaryInst(NIROpcode.ADD,fn.parameters[i%6],NIRConstants.i64(i+1),'nilai_'+i);
 block.addInstruction(inst);hasil.push(inst);
}
let total=hasil[0];
for(let i=1;i<hasil.length;i++){
 const next=new NIRBinaryInst(NIROpcode.ADD,total,hasil[i],'total_'+i);
 block.addInstruction(next);total=next;
}
block.setTerminator(new NIRReturnInst(total));
const lowered=new NusantaraX64AllocatedLowerer().turunkanFungsi(fn);
assert.ok(lowered.bytes.length>0);
assert.ok(lowered.spillCount>0,'kasus tekanan register harus memakai spill');
assert.ok(lowered.frameBytes>=lowered.spillCount*8);
assert.deepEqual([...lowered.bytes.slice(-1)],[0xc3]);
assert.ok(lowered.instructions.some(x=>x.mnemonic==='mov reg, [rbp+disp32]'));
assert.ok(lowered.instructions.some(x=>x.mnemonic==='mov [rbp+disp32], reg'));

const simple=new NIRFunction('identitas',NIRTypes.i64(),[{name:'x',type:NIRTypes.i64()}]);
const entry=simple.createBasicBlock('masuk');entry.setTerminator(new NIRReturnInst(simple.parameters[0]));
const simpleResult=new NusantaraX64AllocatedLowerer().turunkanFungsi(simple);
assert.equal(simpleResult.spillCount,0);
assert.ok(simpleResult.bytes.length>0);
const native=new PipelineNativeNusantara().kompilasiDenganAlokasi(simple,'identitas_alokasi');
assert.ok(native.objekELF.length>64);
assert.deepEqual([...native.executableELF.slice(0,4)],[0x7f,0x45,0x4c,0x46]);
assert.ok(native.alamatEntry>0n);
console.log('[LULUS] Phase 622: allocated lowering, stack spill/reload, callee-save and return.');
