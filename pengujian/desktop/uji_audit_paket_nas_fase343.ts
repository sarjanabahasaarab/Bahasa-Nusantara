import assert from 'node:assert/strict';
import { buatPencatatAuditNAS, type FSJurnalAuditNAS } from '../../src/host/paket/audit-paket-nas';

class FSIngatan implements FSJurnalAuditNAS {
  data = '';
  async mkdir() {}
  async readFile() { if (!this.data) throw Object.assign(new Error('not found'), { code: 'ENOENT' }); return this.data; }
  async appendFile(_jalur: string, isi: string) { this.data += isi; }
  async stat() { return { size: Buffer.byteLength(this.data) }; }
}

async function utama() {
  const fs = new FSIngatan();
  const audit = buatPencatatAuditNAS({ fs, jalurBerkas: '/var/lib/nusantara/audit/nas.jsonl' });
  await audit.catat({ tindakan: 'pasang', idAplikasi: 'contoh.app', berhasil: true, alasan: 'Paket terpasang', waktu: new Date(1700000000000).toISOString() });
  await audit.catat({ tindakan: 'hapus', idAplikasi: 'contoh.app', berhasil: false, alasan: 'Gagal pada /home/user/private dan token=abcdef0123456789abcdef0123456789', waktu: new Date(1700000001000).toISOString() });
  const status = await audit.verifikasi();
  assert.equal(status.valid, true);
  assert.equal(status.jumlah, 2);
  const isi = await audit.baca(1);
  assert.equal(isi.length, 1);
  assert.equal(isi[0].tindakan, 'hapus');
  assert.ok(!isi[0].alasan.includes('/home/user/private'));
  assert.ok(!isi[0].alasan.includes('abcdef0123456789'));
  fs.data = fs.data.replace('"berhasil":false', '"berhasil":true');
  await assert.rejects(() => audit.verifikasi(), /rantai integritas/);
  assert.throws(() => buatPencatatAuditNAS({ fs, jalurBerkas: '/var/lib/../tmp/audit' }), /tidak valid/);
  console.log('Fase343: 8 pemeriksaan audit persisten lulus.');
}
void utama();
