import assert from 'node:assert/strict';
import { rencanakanPemuatanELF64 } from '../../src/runtime/os/process/elf64-load-preflight.js';
function elf(overrides:(v:DataView)=>void=()=>{}):Uint8Array{
 const b=new Uint8Array(176);const v=new DataView(b.buffer);
 b.set([0x7f,0x45,0x4c,0x46,2,1,1]);
 v.setUint16(16,2,true);v.setUint16(18,0x3e,true);v.setUint32(20,1,true);
 v.setBigUint64(24,0x400000n,true);v.setBigUint64(32,64n,true);
 v.setUint16(52,64,true);v.setUint16(54,56,true);v.setUint16(56,1,true);
 v.setUint32(64,1,true);v.setUint32(68,5,true);v.setBigUint64(72,120n,true);
 v.setBigUint64(80,0x400000n,true);v.setBigUint64(96,0n,true);v.setBigUint64(104,4096n,true);v.setBigUint64(112,1n,true);
 overrides(v);return b;
}
const good=rencanakanPemuatanELF64(elf());assert.equal(good.valid,true);assert.equal(good.rencana?.segmen.length,1);
assert.equal(rencanakanPemuatanELF64(new Uint8Array(12)).kodeGalat,'BERKAS_TERPOTONG');
assert.equal(rencanakanPemuatanELF64(elf(v=>v.setUint16(16,3,true))).kodeGalat,'FORMAT_TIDAK_DIDUKUNG');
assert.equal(rencanakanPemuatanELF64(elf(v=>v.setUint32(64,2,true))).kodeGalat,'FORMAT_TIDAK_DIDUKUNG','PT_DYNAMIC harus ditolak pada loader statis.');
assert.equal(rencanakanPemuatanELF64(elf(v=>v.setUint32(64,3,true))).kodeGalat,'FORMAT_TIDAK_DIDUKUNG','PT_INTERP harus ditolak sampai dynamic linker tersedia.');
assert.equal(rencanakanPemuatanELF64(elf(v=>v.setUint32(68,7,true))).kodeGalat,'SEGMEN_TIDAK_VALID');
assert.equal(rencanakanPemuatanELF64(elf(v=>v.setBigUint64(104,0n,true))).kodeGalat,'SEGMEN_TIDAK_VALID');
assert.equal(rencanakanPemuatanELF64(elf(v=>v.setBigUint64(24,0x500000n,true))).kodeGalat,'ENTRY_BUKAN_KODE');
assert.equal(rencanakanPemuatanELF64(elf(v=>v.setBigUint64(72,0xffffffffffffffffn,true))).kodeGalat,'SEGMEN_TIDAK_VALID');
const overlap=elf(v=>{v.setUint16(56,2,true);v.setUint32(120,1,true);v.setUint32(124,4,true);v.setBigUint64(128,176n,true);v.setBigUint64(136,0x400800n,true);v.setBigUint64(152,0n,true);v.setBigUint64(160,1024n,true);v.setBigUint64(168,1n,true);});
assert.equal(rencanakanPemuatanELF64(overlap).kodeGalat,'SEGMEN_TUMPANG_TINDIH');
console.log('[LULUS] Phase 623 ELF64 load preflight validation.');
