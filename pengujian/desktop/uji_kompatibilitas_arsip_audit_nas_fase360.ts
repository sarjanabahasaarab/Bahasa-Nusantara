import assert from 'node:assert/strict';
import { mkdtemp, chmod, readFile, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { buatHostPaketNAS } from '../../src/host/paket/host-paket-nas';
import type { MesinPaketHostNAS } from '../../src/paket/nas-host-service';
import { daftarArsipAuditNAS, pulihkanArsipAuditNAS } from '../../src/desktop/settings/layanan-riwayat-audit-nas';

async function utama() {
  if (process.platform !== 'linux' && process.platform !== 'darwin') { console.log('Fase 360: dilewati; adapter Windows belum tersedia.'); return; }
  const root = await mkdtemp(join(tmpdir(), 'nusantara-host-archive-v360-'));
  await chmod(root, 0o700);
  try {
    let izin = true;
    let kunciTersedia = true;
    const mesin: MesinPaketHostNAS = {
      async pilihPaketNAS() { return '/staging/demo.nas'; },
      async periksaPaketNAS() { return { idAplikasi: 'demo.app', nama: 'Demo', versi: '1.0.0', penerbit: 'uji', ditandatangani: true, penerbitTepercaya: true, targetKompatibel: true, ukuranByte: 100, izin: [], dapatDipasang: true, alasan: [] }; },
      async pasangPaketNAS() { return { sukses: true, pesan: 'OK' }; },
      async daftarAplikasiNAS() { return []; },
      async hapusPaketNAS() { return { sukses: true, pesan: 'OK' }; },
    };
    const journalPath = join(root, 'jurnal', 'nas.jsonl');
    const host = buatHostPaketNAS({
      pilihBerkasNative: async () => '/staging/demo.nas', otorisasiAdministrator: async () => true,
      otorisasiBacaAudit: async () => izin, otorisasiKelolaAudit: async () => izin,
      catatAuditPersisten: async () => undefined, direktoriAplikasi: join(root, 'apps'),
      lokasiTrustStore: join(root, 'trust.json'), lokasiJurnalAudit: journalPath,
      lokasiDirektoriArsipAudit: join(root, 'arsip'), targetHost: 'pc-x86_64', mesinUji: mesin,
      ambilKunciEnkripsiArsipAudit: async (idKunci) => { if (!kunciTersedia) throw new Error('Kunci tidak tersedia'); return { id: idKunci ?? 'uji-v1', kunci: Buffer.alloc(32, 7) }; },
      konfirmasiPemulihanArsipAuditNative: async detail => { assert.match(detail.sha256, /^[a-f0-9]{64}$/); assert.ok(detail.ukuranByte > 0); return true; },
      periksaLingkunganNative: async () => ({ direktoriTerlindungi: true, trustStoreTerlindungi: true, auditPersisten: true }),
    });
    await host.nas.pratinjauPemasangan();
    const rotated = await host.nas.rotasiAudit() as { berhasil: boolean };
    assert.equal(rotated.berhasil, true);
    assert.equal(await readFile(journalPath, 'utf8'), '');
    const listed = await host.nas.daftarArsipAudit() as { berhasil: boolean; arsip: Array<{ nama: string; jumlahEntri: number }> };
    assert.equal(listed.berhasil, true);
    assert.equal(listed.arsip.length, 1);
    assert.equal(listed.arsip[0].jumlahEntri, 1);
    const kompatibelAwal = await host.nas.periksaKompatibilitasArsipAudit() as { berhasil: boolean; kompatibel: boolean; jumlahTerverifikasi: number; jumlahGagal: number };
    assert.equal(kompatibelAwal.berhasil, true);
    assert.equal(kompatibelAwal.kompatibel, true);
    assert.equal(kompatibelAwal.jumlahTerverifikasi, 1);
    kunciTersedia = false;
    const kompatibelGagal = await host.nas.periksaKompatibilitasArsipAudit() as { berhasil: boolean; kompatibel: boolean; jumlahGagal: number };
    assert.equal(kompatibelGagal.berhasil, true);
    assert.equal(kompatibelGagal.kompatibel, false);
    assert.equal(kompatibelGagal.jumlahGagal, 1);
    kunciTersedia = true;
    Object.defineProperty(globalThis, 'window', { configurable: true, value: { nusantaraNative: host } });
    const uiList = await daftarArsipAuditNAS();
    assert.equal(uiList.tersedia, true);
    const restored = await pulihkanArsipAuditNAS(listed.arsip[0].nama);
    assert.equal(restored.berhasil, true);
    assert.ok((await readFile(journalPath, 'utf8')).includes('pratinjau'));
    const secondRestore = await host.nas.pulihkanArsipAudit({ nama: listed.arsip[0].nama }) as { berhasil: boolean };
    assert.equal(secondRestore.berhasil, false, 'Pemulihan tidak boleh menimpa jurnal yang telah berisi data.');
    izin = false;
    const denied = await host.nas.daftarArsipAudit() as { berhasil: boolean };
    assert.equal(denied.berhasil, false, 'Daftar arsip wajib memerlukan otorisasi.');
    console.log('Fase 360: 14 pemeriksaan integrasi host, kompatibilitas kunci, arsip, dan pemulihan lulus.');
  } finally { await rm(root, { recursive: true, force: true }); }
}
void utama();