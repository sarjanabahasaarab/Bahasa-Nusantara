import assert from 'node:assert/strict';
import { rencanakanStackFrame } from '../../src/compiler/targets/kernel/nusantara-x64-stack-frame.js';

const kosong=rencanakanStackFrame({ukuranLokal:0,jumlahSlotSpill:0});
assert.equal(kosong.ukuranFrame,0);
assert.deepEqual(kosong.slot,[]);
const sederhana=rencanakanStackFrame({ukuranLokal:8,jumlahSlotSpill:1});
assert.equal(sederhana.ukuranSpill,8);
assert.equal(sederhana.ukuranFrame,16);
assert.deepEqual(sederhana.slot.map(s=>s.offsetRbp),[-8,-16]);
const aligned=rencanakanStackFrame({ukuranLokal:24,jumlahSlotSpill:2,ukuranSlotSpill:8,alignment:32});
assert.equal(aligned.ukuranFrame,64);
assert.deepEqual(aligned.slot.map(s=>s.offsetRbp),[-24,-32,-40]);
assert.equal(aligned.rspAlignedAfterPrologue,true);
assert.throws(()=>rencanakanStackFrame({ukuranLokal:-1,jumlahSlotSpill:0}),/nonnegatif/u);
assert.throws(()=>rencanakanStackFrame({ukuranLokal:0,jumlahSlotSpill:1,ukuranSlotSpill:0}),/lebih dari nol/u);
assert.throws(()=>rencanakanStackFrame({ukuranLokal:0,jumlahSlotSpill:0,alignment:12}),/pangkat dua/u);
assert.throws(()=>rencanakanStackFrame({ukuranLokal:Number.MAX_SAFE_INTEGER,jumlahSlotSpill:1}),/melampaui batas/u);
console.log('[LULUS] Phase 611: frame alignment, spill offsets, empty frame and invalid inputs.');
