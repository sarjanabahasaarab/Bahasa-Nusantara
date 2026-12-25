/** Phase 606 — uji encoder instruksi x86-64 mandiri. */
import assert from 'node:assert/strict';
import { NusantaraX64Encoder, Register64 } from '../../src/compiler/targets/kernel/nusantara-x64-encoder.js';

const encoder = new NusantaraX64Encoder();
assert.deepEqual([...encoder.movRegisterTujuanDariSumber(Register64.RAX, Register64.RBX).bytes], [0x48, 0x89, 0xd8]);
assert.deepEqual([...encoder.movRegisterTujuanDariSumber(Register64.R9, Register64.R10).bytes], [0x4d, 0x89, 0xd1]);
assert.deepEqual([...encoder.tambahImmediate(Register64.RAX, 5).bytes], [0x48, 0x81, 0xc0, 0x05, 0, 0, 0]);
assert.deepEqual([...encoder.kurangiImmediate(Register64.R8, 1).bytes], [0x49, 0x81, 0xe8, 1, 0, 0, 0]);
assert.deepEqual([...encoder.kalikanRegister(Register64.RAX, Register64.RCX).bytes], [0x48, 0x0f, 0xaf, 0xc1]);
assert.deepEqual([...encoder.kembali().bytes], [0xc3]);
assert.deepEqual([...encoder.gabungkan([encoder.tambahImmediate(Register64.RAX, 2), encoder.kembali()])],
  [0x48, 0x81, 0xc0, 2, 0, 0, 0, 0xc3]);
assert.throws(() => encoder.tambahImmediate(Register64.RAX, 0x80000000), /signed 32-bit/u);
assert.throws(() => encoder.kurangiImmediate(Register64.RAX, 1.5), /signed 32-bit/u);
assert.throws(() => encoder.movRegisterTujuanDariSumber(99 as Register64, Register64.RAX), /Register/u);
console.log('[LULUS] Phase 606: encoding mov/add/sub/imul/ret, REX extension, bounds and concatenation.');
