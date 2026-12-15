import { strict as assert } from 'node:assert';
import { bacaCakupanAuditKeamanan } from '../../src/desktop/settings/layanan-cakupan-audit-keamanan';

const sumberPaket = () => bacaCakupanAuditKeamanan({
  versiApi: 1, nas: { riwayatAudit: async () => ({ berhasil: true, entri: [] }) },
});
const semuaBelumTersedia = (hasil: ReturnType<typeof bacaCakupanAuditKeamanan>) =>
  hasil.every(item => item.status === 'belum_tersedia');

const tersedia = sumberPaket();
assert.equal(tersedia.length, 5);
assert.equal(tersedia[0].status, 'api_tersedia');
assert.ok(semuaBelumTersedia(tersedia.slice(1)));

const versiTidakCocok = bacaCakupanAuditKeamanan({
  versiApi: 2, nas: { riwayatAudit: async () => ({ berhasil: true, entri: [] }) },
});
assert.ok(semuaBelumTersedia(versiTidakCocok));

const tanpaHost = bacaCakupanAuditKeamanan(null);
assert.ok(semuaBelumTersedia(tanpaHost));

const tanpaMetodeAudit = bacaCakupanAuditKeamanan({ versiApi: 1, nas: {} });
assert.ok(semuaBelumTersedia(tanpaMetodeAudit));

assert.deepEqual(tersedia.map(item => item.id),
  ['paket_nas', 'jaringan_dns', 'firewall', 'driver', 'layanan_sistem']);
assert.ok(tersedia.every(item => item.keterangan.length > 10));
console.log('Fase 428 — cakupan sumber audit keamanan: LULUS (6 kelompok pemeriksaan).');
