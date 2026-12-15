/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { buatPaketNAS } from '../../src/paket/nas';
import { daftarKatalogNAS } from '../../src/paket/nas-catalog';

let lulus = 0;
function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
  lulus++;
}

const sementara = fs.mkdtempSync(path.join(os.tmpdir(), 'uji-nas-catalog-'));
try {
  const sumber = path.join(sementara, 'sumber');
  const katalog = path.join(sementara, 'katalog');
  fs.mkdirSync(sumber);
  fs.mkdirSync(katalog);
  fs.writeFileSync(path.join(sumber, 'utama.nusantara'), 'program Halo\nmulai\n tampilkan("Halo")\nselesai\n');
  const dibuat = buatPaketNAS({
    direktoriSumber: sumber,
    berkasKeluaran: path.join(katalog, 'halo.nas'),
    nama: 'Halo Nusantara',
    id: 'id.nusantara.halo',
    versi: '1.0.0',
    target: 'sumber-nusantara',
    titikMasuk: 'utama.nusantara',
  });
  pastikan(dibuat.sukses, 'Fixture paket NAS harus berhasil dibuat.');

  fs.writeFileSync(path.join(katalog, 'rusak.nas'), 'bukan paket');
  fs.writeFileSync(path.join(katalog, 'catatan.txt'), 'Bukan paket NAS');

  const hasil = daftarKatalogNAS(katalog);
  pastikan(hasil.sukses, 'Pemindaian katalog harus berhasil.');
  pastikan(hasil.paket.length === 1, 'Hanya paket NAS valid yang masuk katalog.');
  pastikan(hasil.paket[0].id === 'id.nusantara.halo', 'Identitas paket harus diambil dari manifest tervalidasi.');
  pastikan(hasil.paket[0].versi === '1.0.0', 'Versi paket harus dipertahankan.');
  pastikan(hasil.paket[0].target === 'sumber-nusantara', 'Target paket harus ditampilkan.');
  pastikan(hasil.temuan.length === 1 && hasil.temuan[0].includes('rusak.nas'), 'Paket rusak harus dilaporkan tanpa menggagalkan katalog.');

  fs.copyFileSync(path.join(katalog, 'halo.nas'), path.join(katalog, 'halo-duplikat.nas'));
  const duplikat = daftarKatalogNAS(katalog);
  pastikan(duplikat.paket.length === 1, 'Duplikasi id dan versi tidak boleh muncul dua kali.');
  pastikan(duplikat.temuan.some(x => x.includes('duplikat')), 'Duplikasi identitas-versi harus dilaporkan.');

  const terlaluKecil = daftarKatalogNAS(katalog, { batasPaketByte: 1 });
  pastikan(terlaluKecil.paket.length === 0, 'Batas ukuran harus diberlakukan sebelum validasi arsip.');
  pastikan(terlaluKecil.temuan.length >= 2, 'Paket yang melewati batas harus masuk laporan temuan.');

  console.log('✓ Uji katalog NAS: ' + lulus + ' pemeriksaan lulus.');
} finally {
  fs.rmSync(sementara, { recursive: true, force: true });
}
