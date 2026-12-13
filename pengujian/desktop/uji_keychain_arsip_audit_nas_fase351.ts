import assert from 'node:assert/strict';
import { buatPenyediaKunciArsipAuditOS } from '../../src/host/paket/audit-paket-nas-key-provider';

async function utama() {
  const kunci = Buffer.alloc(32, 9);
  let lookup = '';
  const provider = buatPenyediaKunciArsipAuditOS({
    async ambilKunciAktif() { return { id: 'audit-key-v2', kunci }; },
    async ambilKunci(id) { lookup = id; return id === 'audit-key-v1' ? { id, kunci } : null; },
  });
  const aktif = await provider();
  assert.equal(aktif.id, 'audit-key-v2');
  assert.equal(aktif.kunci.byteLength, 32);
  assert.notEqual(aktif.kunci, kunci, 'Material kunci harus disalin, bukan membocorkan buffer store.');
  const lama = await provider('audit-key-v1');
  assert.equal(lookup, 'audit-key-v1');
  assert.equal(lama.id, 'audit-key-v1');
  await assert.rejects(() => provider('tidak-ada'), /tidak ditemukan/);
  await assert.rejects(() => provider('../rahasia'), /ID kunci/);
  await assert.rejects(() => Promise.resolve(buatPenyediaKunciArsipAuditOS({} as never)), /Adapter keychain/);
  const rusak = buatPenyediaKunciArsipAuditOS({
    async ambilKunciAktif() { return { id: 'rusak', kunci: Buffer.alloc(16) }; },
    async ambilKunci() { return null; },
  });
  await assert.rejects(() => rusak(), /tidak valid/);
  const salahId = buatPenyediaKunciArsipAuditOS({
    async ambilKunciAktif() { return { id: 'aktif', kunci: Buffer.alloc(32) }; },
    async ambilKunci() { return { id: 'id-lain', kunci: Buffer.alloc(32) }; },
  });
  await assert.rejects(() => salahId('diminta'), /tidak valid/);
  const gagal = buatPenyediaKunciArsipAuditOS({
    async ambilKunciAktif() { throw new Error('keychain terkunci'); },
    async ambilKunci() { return null; },
  });
  await assert.rejects(() => gagal(), /keychain terkunci/);
  console.log('Fase 351: 9 pemeriksaan kontrak keychain OS lulus.');
}
void utama();
