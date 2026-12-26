import assert from 'node:assert/strict';
import { PenulisObjekELF64Relokasi } from '../../src/compiler/targets/kernel/nusantara-elf64-relocatable-writer.js';
import { LinkerNativeNusantara } from '../../src/compiler/targets/kernel/nusantara-native-linker.js';
import { PembuatExecutableELF64 } from '../../src/compiler/targets/kernel/nusantara-elf64-executable-builder.js';
import { ELF64Validator } from '../../src/compiler/targets/kernel/elf64-validator.js';

const obj=new PenulisObjekELF64Relokasi().tulis({
 namaFungsi:'mulai',kode:Uint8Array.from([0xe8,0,0,0,0,0xc3]),
 simbolTambahan:[{nama:'fungsi_lain',eksternal:true}],
 relokasi:[{offset:1,simbol:'fungsi_lain',tipe:'R_X86_64_PLT32' as const,addend:-4}],
});
const view=new DataView(obj.buffer,obj.byteOffset,obj.byteLength);
assert.deepEqual([...obj.slice(0,4)],[127,69,76,70]);
assert.equal(view.getUint16(16,true),1);
assert.equal(view.getUint16(60,true),6);
assert.equal(view.getUint16(62,true),3);
const shoff=Number(view.getBigUint64(40,true));
assert.equal(view.getUint32(shoff+2*64+4,true),4); // SHT_RELA
assert.equal(Number(view.getBigUint64(shoff+2*64+32,true)),24);
assert.throws(()=>new PenulisObjekELF64Relokasi().tulis({namaFungsi:'bad',kode:Uint8Array.of(0xc3),relokasi:[{offset:0,simbol:'missing',tipe:'R_X86_64_PC32',addend:0}]}),/tidak valid/u);

const units=[
 {nama:'utama',kode:Uint8Array.from([0xe8,0,0,0,0,0xc3]),simbol:[{nama:'utama',offset:0,ukuran:6}],relokasi:[{offset:1,simbol:'pembantu',tipe:'R_X86_64_PLT32' as const,addend:-4}]},
 {nama:'pembantu',kode:Uint8Array.from([0xb8,42,0,0,0,0xc3]),simbol:[{nama:'pembantu',offset:0,ukuran:6}],relokasi:[]},
];
const linked=new LinkerNativeNusantara().tautkan(units,{alamatDasar:0x400000n,simbolEntry:'utama'});
assert.equal(linked.entryOffset,0);
assert.equal(linked.kode.length,22);
assert.equal(new DataView(linked.kode.buffer).getInt32(1,true),11);
assert.throws(()=>new LinkerNativeNusantara().tautkan([units[0]],{alamatDasar:0x400000n,simbolEntry:'utama'}),/tidak terdefinisi/u);
assert.throws(()=>new LinkerNativeNusantara().tautkan(units,{alamatDasar:0x400000n,simbolEntry:'hilang'}),/entry tidak ditemukan/u);

const exe=new PembuatExecutableELF64().buat({kode:linked.kode,entryOffset:linked.entryOffset});
const ev=new DataView(exe.buffer);
assert.deepEqual([...exe.slice(0,4)],[127,69,76,70]);
assert.equal(ev.getUint16(16,true),2);assert.equal(ev.getUint16(18,true),62);
assert.equal(ev.getBigUint64(24,true),0x401000n);
assert.equal(ev.getUint32(64,true),1);assert.equal(ev.getUint32(68,true),5);
assert.equal(ev.getBigUint64(96,true),22n);
const inspected=ELF64Validator.inspect(exe);
assert.equal(inspected.valid,true,inspected.errors.join('; '));
assert.equal(inspected.hasExecutableLoadSegment,true);
assert.throws(()=>new PembuatExecutableELF64().buat({kode:Uint8Array.of(0xc3),entryOffset:1}),/Entry offset/u);
console.log('[LULUS] Phase 615-619: ELF RELA, symbol resolution, x64 relocation, ET_EXEC header.');
