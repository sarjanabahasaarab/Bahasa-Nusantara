import assert from 'node:assert/strict';
import { NusantaraX64Encoder, Register64 } from '../../src/compiler/targets/kernel/nusantara-x64-encoder.js';
import { rencanakanStackFrame } from '../../src/compiler/targets/kernel/nusantara-x64-stack-frame.js';
import { buatInstruksiSpill } from '../../src/compiler/targets/kernel/nusantara-x64-spill-emitter.js';
import { KondisiLompatanX64, PerakitPercabanganX64 } from '../../src/compiler/targets/kernel/nusantara-x64-branch-assembler.js';
import { PenulisObjekELF64 } from '../../src/compiler/targets/kernel/nusantara-elf64-object-writer.js';

const enc=new NusantaraX64Encoder();
assert.deepEqual([...enc.simpanKeStack(Register64.RBX,-8).bytes],[0x48,0x89,0x9d,0xf8,0xff,0xff,0xff]);
assert.deepEqual([...enc.muatDariStack(Register64.R12,-16).bytes],[0x4c,0x8b,0xa5,0xf0,0xff,0xff,0xff]);
assert.throws(()=>enc.simpanKeStack(Register64.RAX,8),/negatif/u);
const frame=rencanakanStackFrame({ukuranLokal:0,jumlahSlotSpill:2});
const spill=buatInstruksiSpill([{nilai:'sementara',register:Register64.RBX,slot:0}],frame.slot);
assert.equal(spill.simpan.length,1); assert.equal(spill.pulihkan.length,1);
assert.deepEqual([...spill.simpan[0].bytes],[0x48,0x89,0x9d,0xf8,0xff,0xff,0xff]);
assert.throws(()=>buatInstruksiSpill([{nilai:'x',register:Register64.RAX,slot:9}],frame.slot),/tidak tersedia/u);

const asm=new PerakitPercabanganX64();
asm.lompat('akhir').tambah(Uint8Array.from([0x90,0x90])).tandai('akhir').tambah(Uint8Array.from([0xc3]));
const hasil=asm.hasilkan();
assert.deepEqual([...hasil.bytes],[0xe9,2,0,0,0,0x90,0x90,0xc3]);
assert.equal(hasil.label.get('akhir'),7);
const cond=new PerakitPercabanganX64();
cond.lompatJika(KondisiLompatanX64.Sama,'ya').tambah(Uint8Array.from([0xc3])).tandai('ya');
assert.deepEqual([...cond.hasilkan().bytes],[0x0f,0x84,1,0,0,0,0xc3]);
assert.throws(()=>new PerakitPercabanganX64().lompat('hilang').hasilkan(),/tidak ditemukan/u);
assert.throws(()=>new PerakitPercabanganX64().tandai('x').tandai('x'),/duplikat/u);

const obj=new PenulisObjekELF64().tulis({namaSimbol:'fungsi_utama',kode:Uint8Array.from([0x90,0xc3])});
const view=new DataView(obj.buffer,obj.byteOffset,obj.byteLength);
assert.deepEqual([...obj.slice(0,4)],[0x7f,0x45,0x4c,0x46]);
assert.equal(view.getUint16(16,true),1); // ET_REL
assert.equal(view.getUint16(18,true),0x3e);
assert.equal(view.getUint16(60,true),5);
assert.equal(view.getUint16(62,true),2);
assert.equal(view.getBigUint64(40,true)%8n,0n);
assert.throws(()=>new PenulisObjekELF64().tulis({namaSimbol:'bad name',kode:Uint8Array.of(0xc3)}),/tidak valid/u);
assert.throws(()=>new PenulisObjekELF64().tulis({namaSimbol:'kosong',kode:new Uint8Array()}),/berisi byte/u);
console.log('[LULUS] Phase 612-614: spill encoding, rel32 branches and ELF64 relocatable object layout.');
