import assert from 'node:assert/strict';
import { cadangkanKunciAuditNAS, pulihkanCadanganKunciAuditNAS } from '../../src/desktop/settings/layanan-riwayat-audit-nas';

async function utama() {
  let kataSandiDikirim = '';
  let idDikirim = '';
  let restoreResult: unknown = { berhasil: true, id: 'kunci-pulih-362', aktif: false, pesan: 'Pulih nonaktif.' };
  const host = { versiApi: 1, nas: {
    async riwayatAudit() { return { berhasil: true, entri: [] }; },
    async cadangkanKunciArsipAudit(input: { id: string; kataSandi: string }) {
      idDikirim = input.id; kataSandiDikirim = input.kataSandi;
      return { berhasil: true, pesan: 'Cadangan disimpan.' };
    },
    async pulihkanCadanganKunciArsipAudit(input: { kataSandi: string }) {
      kataSandiDikirim = input.kataSandi; return restoreResult;
    },
  }};
  Object.defineProperty(globalThis, 'window', { configurable: true, value: { nusantaraNative: host } });
  const backup = await cadangkanKunciAuditNAS('key-utama', 'KataSandi-Aman-362!');
  assert.equal(backup.berhasil, true);
  assert.equal(idDikirim, 'key-utama');
  assert.equal(kataSandiDikirim, 'KataSandi-Aman-362!');
  assert.equal((await cadangkanKunciAuditNAS('../path', 'KataSandi-Aman-362!')).berhasil, false);
  assert.equal((await cadangkanKunciAuditNAS('key-utama', 'pendek')).berhasil, false);
  const restore = await pulihkanCadanganKunciAuditNAS('KataSandi-Aman-362!');
  assert.equal(restore.berhasil, true);
  assert.equal(restore.id, 'kunci-pulih-362');
  assert.equal(restore.aktif, false);
  restoreResult = { berhasil: true, id: 'kunci-pulih-362', aktif: true };
  assert.equal((await pulihkanCadanganKunciAuditNAS('KataSandi-Aman-362!')).berhasil, false);
  Object.defineProperty(globalThis, 'window', { configurable: true, value: { nusantaraNative: { versiApi: 2, nas: host.nas } } });
  assert.equal((await cadangkanKunciAuditNAS('key-utama', 'KataSandi-Aman-362!')).berhasil, false);
  console.log('Fase 362: 9 pemeriksaan layanan UI cadangan/pemulihan kunci lulus.');
}
void utama();
