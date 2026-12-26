/** Phase 607 — uji lowering NIR integer ke x86-64. */
import assert from 'node:assert/strict';
import { NIRConstants } from '../../src/compiler/nir/constant.js';
import { NIRFunction } from '../../src/compiler/nir/function.js';
import { NIRBinaryInst, NIROpcode } from '../../src/compiler/nir/instruction.js';
import { NIRTypes } from '../../src/compiler/nir/type.js';
import { NIRReturnInst } from '../../src/compiler/nir/terminator.js';
import { NusantaraX64IntegerLowerer } from '../../src/compiler/targets/kernel/nusantara-x64-integer-lowerer.js';

const lowerer = new NusantaraX64IntegerLowerer();
const tambah = new NIRFunction('tambah', NIRTypes.i64(), [
  { name: 'kiri', type: NIRTypes.i64() },
  { name: 'kanan', type: NIRTypes.i64() },
]);
const entry = tambah.createBasicBlock('masuk');
const jumlah = new NIRBinaryInst(NIROpcode.ADD, tambah.parameters[0], tambah.parameters[1], 'jumlah');
entry.addInstruction(jumlah);
entry.setTerminator(new NIRReturnInst(jumlah));
const hasilTambah = lowerer.turunkanFungsi(tambah);
assert.equal(hasilTambah.abi, 'sysv-amd64');
assert.deepEqual([...hasilTambah.bytes], [
  0x53,                         // push rbx (callee-saved)
  0x41, 0x54,                   // push r12 (callee-saved)
  0x41, 0x55,                   // push r13 (temporary result register)
  0x48, 0x89, 0xfb,             // mov rbx, rdi
  0x49, 0x89, 0xf4,             // mov r12, rsi
  0x48, 0x89, 0xd8,             // mov rax, rbx
  0x4c, 0x89, 0xe1,             // mov rcx, r12
  0x48, 0x01, 0xc8,             // add rax, rcx
  0x49, 0x89, 0xc5,             // mov r13, rax
  0x4c, 0x89, 0xe8,             // mov rax, r13
  0x41, 0x5d,                   // pop r13
  0x41, 0x5c,                   // pop r12
  0x5b, 0xc3,                   // pop rbx; ret
]);
const konstanta = new NIRFunction('tambah_tujuh', NIRTypes.i64(), [
  { name: 'nilai', type: NIRTypes.i64() },
]);
const entryKonstanta = konstanta.createBasicBlock('masuk');
const hasil = new NIRBinaryInst(NIROpcode.ADD, konstanta.parameters[0], NIRConstants.i64(7), 'hasil');
entryKonstanta.addInstruction(hasil);
entryKonstanta.setTerminator(new NIRReturnInst(hasil));
const hasilKonstanta = lowerer.turunkanFungsi(konstanta);
assert.ok(hasilKonstanta.bytes.length > 0);
assert.deepEqual([...hasilKonstanta.bytes.slice(-2)], [0x5b, 0xc3]);

const tidakDidukung = new NIRFunction('float_tidak_didukung', NIRTypes.f64());
tidakDidukung.createBasicBlock('masuk').setTerminator(new NIRReturnInst(NIRConstants.float(1.5)));
assert.throws(() => lowerer.turunkanFungsi(tidakDidukung), /hasil i64/u);

const multiBlok = new NIRFunction('multi_blok', NIRTypes.i64());
multiBlok.createBasicBlock('awal');
multiBlok.createBasicBlock('akhir');
assert.throws(() => lowerer.turunkanFungsi(multiBlok), /satu blok/u);
console.log('[LULUS] Phase 607: lowering NIR i64, ABI argumen, aritmetika dan penolakan fitur di luar cakupan.');
