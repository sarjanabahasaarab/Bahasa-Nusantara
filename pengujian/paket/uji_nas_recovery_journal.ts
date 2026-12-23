/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Uji pemulihan jurnal transaksi pembaruan paket NAS.
 */
import * as fs from 'node:fs';
import * as os from 'node:os';
import * as path from 'node:path';
import { createHash } from 'node:crypto';
import { pulihkanPembaruanNAS } from '../../src/paket/nas';

function pastikan(kondisi: unknown, pesan: string): asserts kondisi {
  if (!kondisi) throw new Error(pesan);
}

// Gunakan jalur temp kanonis: pada macOS /var sering menjadi symlink ke /private/var.
const akar = fs.mkdtempSync(path.join(fs.realpathSync(os.tmpdir()), 'uji-jurnal-pemulihan-nas-'));
let lulus = 0;

function cek(kondisi: unknown, pesan: string): void {
  pastikan(kondisi, pesan);
  lulus++;
}

function buatSkenario(nama: string) {
  const induk = path.join(akar, nama);
  const tujuan = path.join(induk, 'aplikasi');
  fs.mkdirSync(induk, { recursive: true });
  const sidik = createHash('sha256').update(path.resolve(tujuan)).digest('hex').slice(0, 24);
  const jurnalPath = path.join(induk, `.nusantara-nas-update-${sidik}.json`);
  const namaSementara = '.nusantara-nas-upgrade-uji';
  const sementara = path.join(induk, namaSementara);
  const cadangan = path.join(sementara, 'versi-sebelumnya');
  fs.mkdirSync(sementara, { recursive: true });
  return { induk, tujuan, jurnalPath, sementara, cadangan, namaSementara };
}

function tulisJurnal(
  skenario: ReturnType<typeof buatSkenario>,
  status: string,
): void {
  fs.writeFileSync(skenario.jurnalPath, JSON.stringify({
    format: 'NUSANTARA-NAS-UPDATE',
    versi: 1,
    tujuan: path.basename(skenario.tujuan),
    direktoriSementara: skenario.namaSementara,
    status,
  }) + '\n');
}

try {
  // Tidak ada jurnal: pemulihan harus menjadi operasi aman tanpa efek samping.
  {
    const s = buatSkenario('tanpa-jurnal');
    const hasil = pulihkanPembaruanNAS(s.tujuan);
    cek(hasil.sukses, 'Tidak adanya jurnal harus dianggap kondisi normal.');
    cek(fs.existsSync(s.sementara), 'Tanpa jurnal, pemulihan tidak boleh menghapus direktori lain.');
  }

  // Versi lama sudah dipindah: cadangan harus dipulihkan ke lokasi instalasi.
  {
    const s = buatSkenario('pulihkan-versi-lama');
    fs.mkdirSync(s.cadangan, { recursive: true });
    fs.writeFileSync(path.join(s.cadangan, 'penanda.txt'), 'versi-lama');
    tulisJurnal(s, 'versi-lama-dipindah');
    const hasil = pulihkanPembaruanNAS(s.tujuan);
    cek(hasil.sukses, 'Cadangan versi lama harus dipulihkan setelah pemindahan terhenti.');
    cek(fs.readFileSync(path.join(s.tujuan, 'penanda.txt'), 'utf8') === 'versi-lama', 'Isi versi lama harus tetap utuh.');
    cek(!fs.existsSync(s.jurnalPath) && !fs.existsSync(s.sementara), 'Jurnal dan staging harus dibersihkan setelah pemulihan.');
  }

  // Versi baru sudah terpasang: pertahankan tujuan dan bersihkan cadangan.
  {
    const s = buatSkenario('selesai-versi-baru');
    fs.mkdirSync(s.tujuan, { recursive: true });
    const isiVersiBaru = 'versi-baru';
    fs.writeFileSync(path.join(s.tujuan, 'penanda.txt'), isiVersiBaru);
    // Status "versi-baru-terpasang" hanya boleh dibersihkan setelah payload
    // benar-benar cocok dengan manifest NAS yang valid, bukan sekadar marker.
    fs.writeFileSync(path.join(s.tujuan, 'manifest.nas.json'), JSON.stringify({
      format: 'NUSANTARA-APP',
      versiFormat: 1,
      id: 'id.nusantara.uji-pemulihan',
      nama: 'Uji Pemulihan NAS',
      versi: '1.0.0',
      target: 'sumber-nusantara',
      titikMasuk: 'penanda.txt',
      izin: [],
      berkas: [{
        jalur: 'penanda.txt',
        ukuran: Buffer.byteLength(isiVersiBaru),
        sha256: createHash('sha256').update(isiVersiBaru).digest('hex'),
      }],
    }) + '\\n');
    fs.mkdirSync(s.cadangan, { recursive: true });
    tulisJurnal(s, 'versi-baru-terpasang');
    const hasil = pulihkanPembaruanNAS(s.tujuan);
    cek(hasil.sukses, 'Transaksi yang sudah memasang versi baru harus diselesaikan.');
    cek(fs.readFileSync(path.join(s.tujuan, 'penanda.txt'), 'utf8') === 'versi-baru', 'Versi baru yang terpasang tidak boleh dihapus.');
    cek(!fs.existsSync(s.jurnalPath) && !fs.existsSync(s.sementara), 'Cadangan dan jurnal transaksi selesai harus dibersihkan.');
  }

  // Status siap sebelum pemindahan: instalasi lama tetap dipertahankan.
  {
    const s = buatSkenario('siap-belum-dipindah');
    fs.mkdirSync(s.tujuan, { recursive: true });
    fs.writeFileSync(path.join(s.tujuan, 'penanda.txt'), 'tetap-ada');
    tulisJurnal(s, 'siap');
    const hasil = pulihkanPembaruanNAS(s.tujuan);
    cek(hasil.sukses, 'Jurnal siap dengan instalasi lama harus dapat dibersihkan.');
    cek(fs.readFileSync(path.join(s.tujuan, 'penanda.txt'), 'utf8') === 'tetap-ada', 'Instalasi lama harus tetap utuh.');
    cek(!fs.existsSync(s.jurnalPath) && !fs.existsSync(s.sementara), 'Staging transaksi yang belum dimulai harus dibersihkan.');
  }

  // Direktori staging berupa symlink tidak boleh mengarahkan pemulihan ke luar area transaksi.
  {
    const s = buatSkenario('staging-symlink');
    const luar = path.join(akar, 'staging-di-luar');
    const tujuanLama = path.join(s.tujuan, 'penanda.txt');
    fs.mkdirSync(s.tujuan, { recursive: true });
    fs.writeFileSync(tujuanLama, 'instalasi-lama');
    fs.mkdirSync(path.join(luar, 'versi-sebelumnya'), { recursive: true });
    fs.writeFileSync(path.join(luar, 'versi-sebelumnya', 'penanda.txt'), 'cadangan-luar');
    fs.rmSync(s.sementara, { recursive: true, force: true });
    fs.symlinkSync(luar, s.sementara, 'dir');
    tulisJurnal(s, 'versi-lama-dipindah');
    const hasil = pulihkanPembaruanNAS(s.tujuan);
    cek(!hasil.sukses, 'Direktori staging berupa symlink harus ditolak.');
    cek(fs.readFileSync(tujuanLama, 'utf8') === 'instalasi-lama', 'Instalasi tujuan tidak boleh dihapus ketika staging adalah symlink.');
    cek(fs.readFileSync(path.join(luar, 'versi-sebelumnya', 'penanda.txt'), 'utf8') === 'cadangan-luar', 'Cadangan di luar area transaksi tidak boleh dipindahkan.');
    cek(fs.lstatSync(s.sementara).isSymbolicLink() && fs.existsSync(s.jurnalPath), 'Symlink dan jurnal harus dipertahankan untuk pemeriksaan manual.');
  }

  // Jurnal rusak: hentikan pemulihan dan pertahankan bukti untuk pemeriksaan manual.
  {
    const s = buatSkenario('jurnal-rusak');
    fs.writeFileSync(path.join(s.sementara, 'bukti.txt'), 'jangan-hapus');
    fs.writeFileSync(s.jurnalPath, JSON.stringify({
      format: 'NUSANTARA-NAS-UPDATE',
      versi: 1,
      tujuan: path.basename(s.tujuan),
      direktoriSementara: s.namaSementara,
      status: 'status-tidak-dikenal',
    }));
    const hasil = pulihkanPembaruanNAS(s.tujuan);
    cek(!hasil.sukses, 'Status jurnal yang tidak dikenal harus ditolak.');
    cek(fs.existsSync(s.jurnalPath), 'Jurnal tidak valid harus dipertahankan untuk pemeriksaan manual.');
    cek(fs.readFileSync(path.join(s.sementara, 'bukti.txt'), 'utf8') === 'jangan-hapus', 'Data transaksi tidak valid tidak boleh dihapus.');
  }

  console.log(`[NAS Recovery Journal] ${lulus} pemeriksaan lulus.`);
} finally {
  fs.rmSync(akar, { recursive: true, force: true });
}
