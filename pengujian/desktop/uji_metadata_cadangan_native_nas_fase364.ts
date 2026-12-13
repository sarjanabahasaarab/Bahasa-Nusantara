import assert from 'node:assert/strict';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';
import type { KunciArsipAuditNAS } from '../../src/host/paket/audit-paket-nas-crypto';

async function utama() {
  const records = new Map<string, Uint8Array>([['kunci-uji-364', new Uint8Array(32).fill(64)]]);
  const metadata: { value: { terakhirDisimpanPada: string; idKunci: string; ukuranByte: number; sha256: string } | null } = { value: null };
  let bundleDisimpan = '';
  let catatBerhasil = true;
  const native = {
    async simpanKunciBaru(id: string, material: Uint8Array) {
      if (records.has(id)) throw new Error('ID sudah ada');
      records.set(id, new Uint8Array(material));
    },
    async tetapkanKunciAktifAtomik(id: string) {
      if (!records.has(id)) throw new Error('Kunci tidak ditemukan');
    },
    async bacaKunciAktif(): Promise<KunciArsipAuditNAS> {
      const key = records.get('kunci-uji-364');
      if (!key) throw new Error('Kunci tidak ditemukan');
      return { id: 'kunci-uji-364', kunci: new Uint8Array(key) };
    },
    async bacaKunci(id: string): Promise<KunciArsipAuditNAS | null> {
      const key = records.get(id);
      return key ? { id, kunci: new Uint8Array(key) } : null;
    },
  };
  const mesin: MesinPaketHostNAS = {
    async pilihPaketNAS() { return null; },
    async periksaPaketNAS() { throw new Error('Tidak dipakai'); },
    async pasangPaketNAS() { throw new Error('Tidak dipakai'); },
    async daftarAplikasiNAS() { return []; },
    async hapusPaketNAS() { return { sukses: true, pesan: 'OK' }; },
  };
  const host = buatHostPaketNAS({
    pilihBerkasNative: async () => null,
    otorisasiAdministrator: async () => true,
    otorisasiKelolaAudit: async () => true,
    catatAuditPersisten: async () => undefined,
    direktoriAplikasi: '/host/apps',
    lokasiTrustStore: '/host/trust.json',
    targetHost: 'pc-x86_64',
    mesinUji: mesin,
    penyimpananSiklusKunciArsipAudit: { platform: 'linux', native },
    simpanCadanganKunciNative: async (_nama, isi) => { bundleDisimpan = isi; return true; },
    catatMetadataCadanganKunciNative: async nilai => {
      if (!catatBerhasil) return false;
      metadata.value = nilai;
      return true;
    },
    statusCadanganKunciNative: async () => metadata.value
      ? { tersedia: true, ...metadata.value }
      : { tersedia: false },
  });
  const hasil = await host.nas.cadangkanKunciArsipAudit({ id: 'kunci-uji-364', kataSandi: 'KataSandi-Uji-Phase364!' }) as { berhasil: boolean; metadataTercatat: boolean };
  assert.equal(hasil.berhasil, true);
  assert.equal(hasil.metadataTercatat, true);
  assert.ok(bundleDisimpan.includes('nusantara-nas-key-backup'));
  assert.ok(metadata.value);
  assert.equal(metadata.value.idKunci, 'kunci-uji-364');
  assert.equal(metadata.value.ukuranByte, Buffer.byteLength(bundleDisimpan, 'utf8'));
  const status = await host.nas.statusCadanganKunciArsipAudit() as { berhasil: boolean; tersedia: boolean; idKunci: string };
  assert.equal(status.berhasil, true);
  assert.equal(status.tersedia, true);
  assert.equal(status.idKunci, 'kunci-uji-364');

  catatBerhasil = false;
  const gagalMetadata = await host.nas.cadangkanKunciArsipAudit({ id: 'kunci-uji-364', kataSandi: 'KataSandi-Uji-Phase364!' }) as { berhasil: boolean; metadataTercatat: boolean };
  assert.equal(gagalMetadata.berhasil, true, 'Berkas yang sudah disimpan tetap dilaporkan berhasil');
  assert.equal(gagalMetadata.metadataTercatat, false, 'Metadata yang gagal dicatat tidak boleh diklaim berhasil');
  console.log('Fase 364: 9 pemeriksaan integrasi penyimpanan metadata native lulus.');
}
void utama().catch(error => { console.error(error); process.exitCode = 1; });
