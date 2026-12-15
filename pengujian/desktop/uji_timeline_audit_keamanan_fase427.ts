import { strict as assert } from 'node:assert';
import { bacaRiwayatAuditNAS } from '../../src/desktop/settings/layanan-riwayat-audit-nas';

const asli = (globalThis as any).window;
const setHost = (riwayatAudit: (...args: any[]) => unknown, versiApi = 1) => {
  Object.defineProperty(globalThis, 'window', { configurable: true, value: {
    nusantaraNative: { versiApi, nas: { riwayatAudit } },
  } });
};

async function main() {
  try {
    const catatan = { tindakan: 'pasang', idAplikasi: 'contoh.app', berhasil: true,
      alasan: 'Tanda tangan dan integritas lolos.', waktu: '2026-12-13T10:00:00.000Z' };
    setHost(async (input) => { assert.equal(input.terakhir, 5); return { berhasil: true, entri: [catatan] }; });
    const ok = await bacaRiwayatAuditNAS(5);
    assert.equal(ok.tersedia, true);
    assert.equal(ok.entri.length, 1);
    assert.equal(ok.entri[0].idAplikasi, 'contoh.app');

    setHost(async () => ({ berhasil: true, entri: [] }));
    assert.equal((await bacaRiwayatAuditNAS()).tersedia, true);

    setHost(async () => ({ berhasil: false, pesan: 'Akses ditolak.' }));
    const denied = await bacaRiwayatAuditNAS();
    assert.equal(denied.tersedia, false);
    assert.equal(denied.entri.length, 0);

    setHost(async () => ({ berhasil: true, entri: [{ ...catatan, tindakan: 'ubah-trust' }] }));
    assert.equal((await bacaRiwayatAuditNAS()).tersedia, false);

    setHost(async () => ({ berhasil: true, entri: [{ ...catatan, waktu: 'bukan-waktu' }] }));
    assert.equal((await bacaRiwayatAuditNAS()).tersedia, false);

    setHost(async () => ({ berhasil: true, entri: [{ ...catatan, idAplikasi: '../rahasia' }] }));
    assert.equal((await bacaRiwayatAuditNAS()).tersedia, false);

    setHost(async () => { throw new Error('internal'); });
    assert.equal((await bacaRiwayatAuditNAS()).tersedia, false);

    setHost(async () => ({ berhasil: true, entri: [] }), 2);
    assert.equal((await bacaRiwayatAuditNAS()).tersedia, false);

    assert.equal((await bacaRiwayatAuditNAS(0)).tersedia, false);
    console.log('Fase 427 — timeline audit keamanan: LULUS (9 skenario).');
  } finally {
    if (asli === undefined) delete (globalThis as any).window;
    else Object.defineProperty(globalThis, 'window', { configurable: true, value: asli });
  }
}
void main();
