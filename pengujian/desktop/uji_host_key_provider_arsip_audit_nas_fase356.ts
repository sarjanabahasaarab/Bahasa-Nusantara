import assert from 'node:assert/strict';
import { mkdtemp, chmod, readFile, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';

async function utama() {
  if (process.platform !== 'linux' && process.platform !== 'darwin') {
    console.log('Fase 356: pengujian filesystem dilewati pada platform non-POSIX.');
    return;
  }
  const root = await mkdtemp(join(tmpdir(), 'nusantara-host-key-provider-v356-'));
  await chmod(root, 0o700);
  try {
    const records = new Map<string, Uint8Array>();
    const native = {
      async baca(target: string) {
        const blob = records.get(target);
        return blob ? { jenis: 'generic' as const, blob: new Uint8Array(blob) } : null;
      },
      async tulis(target: string, blob: Uint8Array) {
        records.set(target, new Uint8Array(blob));
      },
    };
    records.set('NusantaraOS/NASAudit/key/host-v1', new Uint8Array(32).fill(9));
    records.set('NusantaraOS/NASAudit/active', new TextEncoder().encode('host-v1'));

    const mesin: MesinPaketHostNAS = {
      async pilihPaketNAS() { return '/staging/demo.nas'; },
      async periksaPaketNAS() { return { idAplikasi: 'demo.app', nama: 'Demo', versi: '1.0.0', penerbit: 'uji', ditandatangani: true, penerbitTepercaya: true, targetKompatibel: true, ukuranByte: 100, izin: [], dapatDipasang: true, alasan: [] }; },
      async pasangPaketNAS() { return { sukses: true, pesan: 'OK' }; },
      async daftarAplikasiNAS() { return []; },
      async hapusPaketNAS() { return { sukses: true, pesan: 'OK' }; },
    };
    const host = buatHostPaketNAS({
      pilihBerkasNative: async () => '/staging/demo.nas',
      otorisasiAdministrator: async () => true,
      otorisasiKelolaAudit: async () => true,
      catatAuditPersisten: async () => undefined,
      direktoriAplikasi: join(root, 'apps'),
      lokasiTrustStore: join(root, 'trust.json'),
      lokasiJurnalAudit: join(root, 'journal', 'nas.jsonl'),
      lokasiDirektoriArsipAudit: join(root, 'archives'),
      targetHost: 'pc-x86_64',
      mesinUji: mesin,
      providerKunciArsipAudit: { platform: 'win32', windows: { platform: 'win32', native } },
      periksaLingkunganNative: async () => ({ direktoriTerlindungi: true, trustStoreTerlindungi: true, auditPersisten: true }),
    });
    const status = await host.status();
    assert.equal(status.statusKunciArsipAudit, 'siap');
    assert.equal(status.kemampuan.enkripsiArsipAudit, true);

    const noKeyHost = buatHostPaketNAS({
      pilihBerkasNative: async () => '/staging/demo.nas',
      otorisasiAdministrator: async () => true,
      otorisasiKelolaAudit: async () => true,
      catatAuditPersisten: async () => undefined,
      direktoriAplikasi: join(root, 'apps-no-key'),
      lokasiTrustStore: join(root, 'trust-no-key.json'),
      lokasiJurnalAudit: join(root, 'journal-no-key', 'nas.jsonl'),
      lokasiDirektoriArsipAudit: join(root, 'archives-no-key'),
      targetHost: 'pc-x86_64',
      mesinUji: mesin,
      providerKunciArsipAudit: { platform: 'darwin' },
    });
    const noKeyStatus = await noKeyHost.status();
    assert.equal(noKeyStatus.statusKunciArsipAudit, 'binding_tidak_tersedia');
    assert.equal(noKeyStatus.kemampuan.enkripsiArsipAudit, false);

    await host.nas.pratinjauPemasangan();
    const rotated = await host.nas.rotasiAudit() as { berhasil: boolean };
    assert.equal(rotated.berhasil, true);
    const listing = await host.nas.daftarArsipAudit() as { berhasil: boolean; arsip: Array<{ terenkripsi: boolean }> };
    assert.equal(listing.berhasil, true);
    assert.equal(listing.arsip.length, 1);
    assert.equal(listing.arsip[0].terenkripsi, true);
    const raw = await readFile(join(root, 'archives', (await (await import('node:fs/promises')).readdir(join(root, 'archives')))[0]), 'utf8');
    assert.ok(raw.includes('AES-256-GCM') || raw.includes('aes-256-gcm') || raw.includes('"versi"'), 'Arsip tersimpan sebagai envelope terenkripsi.');
    assert.ok(!raw.includes('pratinjau'), 'Isi audit tidak boleh terbaca sebagai teks biasa di arsip terenkripsi.');
    console.log('Fase 356: 8 pemeriksaan integrasi host/provider keychain lulus.');
  } finally {
    await rm(root, { recursive: true, force: true });
  }
}
void utama().catch(error => { console.error(error); process.exitCode = 1; });
