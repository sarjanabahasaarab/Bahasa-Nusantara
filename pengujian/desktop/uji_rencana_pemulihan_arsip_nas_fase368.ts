import assert from 'node:assert/strict';
import { buatRencanaPemulihanArsipNAS, cocokkanArsipDenganRencanaNAS } from '../../src/host/paket/audit-paket-nas-recovery-plan';

const nama = 'audit-0123456789abcdef01234567.nas-archive.json';
const arsipAsli = JSON.stringify({ format: 'arsip-audit-plain', versi: 1, isi: 'jurnal terverifikasi' });
const rencana = buatRencanaPemulihanArsipNAS(nama, arsipAsli, '2026-12-13T00:00:00.000Z');
assert.equal(rencana.nama, nama);
assert.equal(rencana.ukuranByte, Buffer.byteLength(arsipAsli, 'utf8'));
assert.match(rencana.sha256, /^[a-f0-9]{64}$/);
assert.equal(cocokkanArsipDenganRencanaNAS(rencana, arsipAsli), true);
assert.equal(cocokkanArsipDenganRencanaNAS(rencana, arsipAsli + ' '), false, 'Perubahan satu byte harus membatalkan rencana.');
assert.equal(cocokkanArsipDenganRencanaNAS({ ...rencana, sha256: '0'.repeat(64) }, arsipAsli), false);
assert.equal(cocokkanArsipDenganRencanaNAS({ ...rencana, ukuranByte: rencana.ukuranByte + 1 }, arsipAsli), false);
assert.throws(() => buatRencanaPemulihanArsipNAS('../arsip', arsipAsli), /Nama arsip/);
assert.throws(() => buatRencanaPemulihanArsipNAS(nama, ''), /Ukuran arsip/);
assert.throws(() => buatRencanaPemulihanArsipNAS(nama, arsipAsli, 'bukan-waktu'), /Waktu/);
console.log('Fase 368: 8 pemeriksaan rencana pemulihan arsip lulus.');
