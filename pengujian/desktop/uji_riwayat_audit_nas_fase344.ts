import assert from 'node:assert/strict';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { FSJurnalAuditNAS } from '../../src/host/paket/audit-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';
import { bacaRiwayatAuditNAS } from '../../src/desktop/settings/layanan-riwayat-audit-nas';

class FSIngatan implements FSJurnalAuditNAS {
  data = '';
  async mkdir() {}
  async readFile() {
    if (!this.data) throw Object.assign(new Error('not found'), { code: 'ENOENT' });
    return this.data;
  }
  async appendFile(_jalur: string, isi: string) { this.data += isi; }
}

async function utama() {
  const fs = new FSIngatan();
  let bolehBaca = false;
  const mesin: MesinPaketHostNAS = {
    async pilihPaketNAS() { return '/staging/demo.nas'; },
    async periksaPaketNAS() {
      return {
        idAplikasi: 'demo.app', nama: 'Demo', versi: '1.0.0', penerbit: 'penerbit-uji',
        ditandatangani: true, penerbitTepercaya: true, targetKompatibel: true,
        ukuranByte: 100, izin: [], dapatDipasang: true, alasan: [],
      };
    },
    async pasangPaketNAS() { return { sukses: true, pesan: 'Terpasang.' }; },
    async daftarAplikasiNAS() { return []; },
    async hapusPaketNAS() { return { sukses: true, pesan: 'Dihapus.' }; },
  };
  const host = buatHostPaketNAS({
    pilihBerkasNative: async () => '/staging/demo.nas',
    otorisasiAdministrator: async () => true,
    otorisasiBacaAudit: async () => bolehBaca,
    catatAuditPersisten: async () => undefined,
    penyimpananAudit: { fs, jalurBerkas: '/var/lib/nusantara/audit/nas.jsonl' },
    direktoriAplikasi: '/var/lib/nusantara/apps',
    lokasiTrustStore: '/var/lib/nusantara/trust.json',
    targetHost: 'pc-x86_64',
    mesinUji: mesin,
  });
  await host.nas.pratinjauPemasangan();
  const ditolak = await host.nas.riwayatAudit({ terakhir: 20 }) as { berhasil: boolean };
  assert.equal(ditolak.berhasil, false, 'Riwayat wajib ditolak tanpa izin admin.');
  bolehBaca = true;
  const diizinkan = await host.nas.riwayatAudit({ terakhir: 20 }) as { berhasil: boolean; entri: unknown[] };
  assert.equal(diizinkan.berhasil, true);
  assert.equal(diizinkan.entri.length, 1);

  Object.defineProperty(globalThis, 'window', {
    configurable: true,
    value: { nusantaraNative: host },
  });
  const ui = await bacaRiwayatAuditNAS(20);
  assert.equal(ui.tersedia, true);
  assert.equal(ui.entri[0].tindakan, 'pratinjau');
  assert.equal(ui.entri[0].idAplikasi, 'demo.app');
  assert.equal((await bacaRiwayatAuditNAS(0)).tersedia, false);

  const berkas = await import('node:fs/promises');
  const sumber = await berkas.readFile('src/desktop/PusatPengaturan.tsx', 'utf8');
  assert.ok(/case 'pusat-keamanan':\s*return[\s\S]*?<RiwayatAktivitasNAS\s*\/>/.test(sumber), "Riwayat audit harus tetap terhubung pada panel Pusat Keamanan.");
  assert.ok(sumber.includes('<RiwayatAktivitasNAS />'));
  console.log('Fase 344: 8 pemeriksaan riwayat audit Pengaturan lulus.');
}
void utama();
