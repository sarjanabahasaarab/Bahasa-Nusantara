import { strict as assert } from 'node:assert';
import { hapusPaketNASDesktop, pasangPaketNASDesktop, pratinjauPaketNASDesktop } from '../../src/desktop/settings/layanan-operasi-nas';

async function jalankan() {
  const g = globalThis as typeof globalThis & { window?: unknown };
  const old = g.window;
  try {
    g.window = {} as never;
    assert.equal((await pratinjauPaketNASDesktop()).tersedia, false);
    assert.equal((await pasangPaketNASDesktop('token-yang-tidak-valid', [], [])).berhasil, false);
    assert.equal((await hapusPaketNASDesktop('id.aplikasi', 'id.lain')).berhasil, false);

    let dipasang: unknown;
    let dihapus: unknown;
    const preview = { idPratinjau: 'token_preview_1234567890', idAplikasi: 'id.nusantara.editor', nama: 'Editor', versi: '1.0.0', penerbit: 'Penerbit NUSANTARA', ditandatangani: true, penerbitTepercaya: true, targetKompatibel: true, ukuranByte: 4096, izin: ['berkas-baca','jaringan'], dapatDipasang: true, alasan: [] };
    const kemampuanAman = { pemilihBerkasNative: true, otorisasiAdministrator: true, auditPersisten: true, direktoriTerlindungi: true, trustStoreTerlindungi: true, verifikasiDependensi: true, jurnalTransaksi: true, pemulihanOtomatis: true, isolasiPaket: true, validasiDependensiSaatCommit: true };
    const statusAman = async () => ({ tersedia: true, api: 1, kemampuan: kemampuanAman, alasan: [] });
    const hostAman = {
      pratinjauPemasangan: async () => preview,
      periksaDependensi: async () => ({}),
      pasangDenganValidasiDependensi: async (input: unknown) => { dipasang = input; return { berhasil: true, pesan: 'Terpasang' }; },
      hapus: async (input: unknown) => { dihapus = input; return { berhasil: true, pesan: 'Dihapus' }; },
    };
    g.window = { nusantaraNative: { versiApi: 1, status: statusAman, nas: hostAman } } as never;
    const p = await pratinjauPaketNASDesktop();
    assert.equal(p.pratinjau?.dapatDipasang, true);
    const snapshot: Array<{id:string;versiDiminta:string;versiTerpasang:string|null;status:'terpenuhi'}> = [];
    assert.equal((await pasangPaketNASDesktop(preview.idPratinjau, ['berkas-baca','jaringan'], snapshot)).berhasil, true);
    assert.deepEqual(dipasang, { idPratinjau: preview.idPratinjau, izinDisetujui: ['berkas-baca','jaringan'], dependensiDiharapkan: [] });
    assert.equal((await hapusPaketNASDesktop('id.nusantara.editor', 'id.nusantara.editor')).berhasil, true);
    assert.deepEqual(dihapus, { idAplikasi: 'id.nusantara.editor', konfirmasiId: 'id.nusantara.editor' });

    g.window = { nusantaraNative: { versiApi: 1, status: statusAman, nas: { ...hostAman, pratinjauPemasangan: async () => ({ ...preview, penerbitTepercaya: false }) } } } as never;
    assert.equal((await pratinjauPaketNASDesktop()).pratinjau?.dapatDipasang, false);

    g.window = { nusantaraNative: { versiApi: 1, status: statusAman, nas: { ...hostAman, pratinjauPemasangan: async () => ({ ...preview, izin: ['izin-tidak-dikenal'] }) } } } as never;
    assert.match((await pratinjauPaketNASDesktop()).pesan, /ditolak/i);

    let operasiTerpanggil = false;
    const hostTidakSiap = { ...hostAman,
      pratinjauPemasangan: async () => { operasiTerpanggil = true; return preview; },
      pasangDenganValidasiDependensi: async () => { operasiTerpanggil = true; return { berhasil: true, pesan: 'tidak boleh' }; },
      hapus: async () => { operasiTerpanggil = true; return { berhasil: true, pesan: 'tidak boleh' }; },
    };
    g.window = { nusantaraNative: { versiApi: 1, status: async () => ({ tersedia: false, api: 1, kemampuan: { ...kemampuanAman, otorisasiAdministrator: false }, alasan: ['Otorisasi admin belum aktif'] }), nas: hostTidakSiap } } as never;
    assert.equal((await pratinjauPaketNASDesktop()).tersedia, false);
    assert.equal((await pasangPaketNASDesktop(preview.idPratinjau, ['berkas-baca','jaringan'], snapshot)).berhasil, false);
    assert.equal((await hapusPaketNASDesktop('id.nusantara.editor', 'id.nusantara.editor')).berhasil, false);
    assert.equal(operasiTerpanggil, false, 'Host operasi tidak boleh dipanggil saat status keamanan gagal');
  } finally {
    if (old === undefined) Reflect.deleteProperty(g, 'window'); else g.window = old;
  }
  console.log('Fase 339 — gerbang operasi paket NAS: LULUS (8 skenario).');
}
void jalankan();
