/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA CLI Application Generator (Phase 33)
 * Validator Lokasi dan Jalur Sistem Berkas
 */

import { PembacaBerkas } from '../modul/pembacaBerkas';

export interface HasilValidasiJalur {
  valid: boolean;
  pesan?: string;
  jalurAbsolut: string;
  apakahAda: boolean;
  apakahKosong: boolean;
}

const JALUR_BERBAHAYA_SISTEM = [
  '/',
  '/bin',
  '/boot',
  '/dev',
  '/etc',
  '/home',
  '/lib',
  '/lib64',
  '/opt',
  '/proc',
  '/root',
  '/run',
  '/sbin',
  '/sys',
  '/usr',
  '/var',
  'c:/',
  'c:/windows',
  'c:/program files',
  'c:/program files (x86)',
];

/**
 * Memvalidasi lokasi direktori target pembuatan proyek baru.
 */
export function validasiJalurTujuan(
  pembaca: PembacaBerkas,
  direktoriBasis: string,
  namaProyek: string,
  opsi?: { force?: boolean }
): HasilValidasiJalur {
  const jalurGabung = pembaca.gabungJalur(direktoriBasis, namaProyek);
  const jalurAbsolut = pembaca.normalisasiJalur(pembaca.jalurAbsolut(jalurGabung));

  // 1. Perlindungan direktori sistem root
  const normalisasiKecil = jalurAbsolut.toLowerCase().replace(/\\/g, '/');
  for (const berbahaya of JALUR_BERBAHAYA_SISTEM) {
    if (normalisasiKecil === berbahaya || normalisasiKecil === berbahaya + '/') {
      return {
        valid: false,
        pesan: `Direktori target '${jalurAbsolut}' mengarah ke direktori sistem yang dilarang.`,
        jalurAbsolut,
        apakahAda: true,
        apakahKosong: false,
      };
    }
  }

  // 2. Periksa apakah sudah ada
  const apakahAda = pembaca.apakahAda(jalurAbsolut);
  let apakahKosong = true;

  if (apakahAda) {
    if (typeof pembaca.daftarDirektori === 'function') {
      try {
        const daftar = pembaca.daftarDirektori(jalurAbsolut);
        apakahKosong = daftar.length === 0;
      } catch {
        apakahKosong = false;
      }
    } else {
      // Jika pembaca memori tanpa daftarDirektori, periksa apakah ada berkas dengan prefiks ini
      if (typeof (pembaca as any).dapatkanSemuaBerkas === 'function') {
        const semua: Map<string, string> = (pembaca as any).dapatkanSemuaBerkas();
        let hitung = 0;
        const prefix = jalurAbsolut.endsWith('/') ? jalurAbsolut : jalurAbsolut + '/';
        for (const k of semua.keys()) {
          if (k.startsWith(prefix)) {
            hitung++;
          }
        }
        apakahKosong = hitung === 0;
      }
    }

    if (!apakahKosong && !opsi?.force) {
      return {
        valid: false,
        pesan: `Direktori target '${jalurAbsolut}' sudah ada dan berisi berkas. Gunakan nama proyek lain atau tambahkan opsi '--force' untuk menimpa.`,
        jalurAbsolut,
        apakahAda: true,
        apakahKosong: false,
      };
    }
  }

  return {
    valid: true,
    jalurAbsolut,
    apakahAda,
    apakahKosong,
  };
}

/**
 * Memastikan jalur file yang hendak ditulis tidak mengalami path traversal
 * dan tetap berada di dalam direktori proyek.
 */
export function periksaJalurBerkasAman(
  pembaca: PembacaBerkas,
  direktoriAkarProyek: string,
  jalurRelatif: string
): string {
  if (typeof jalurRelatif !== 'string' || jalurRelatif.length === 0 || jalurRelatif.includes('\0')) {
    throw new Error('Jalur berkas wajib berupa string relatif yang tidak kosong.');
  }

  // Tolak jalur absolut, drive Windows, UNC, dan setiap segmen traversal,
  // termasuk bentuk yang sebelumnya lolos seperti tepat ".." atau "a/../b".
  const jalurNormal = jalurRelatif.replace(/\\/g, '/');
  if (
    jalurNormal.startsWith('/') ||
    /^[a-zA-Z]:/.test(jalurNormal) ||
    jalurNormal.startsWith('//') ||
    jalurNormal.split('/').some((segmen) => segmen === '..' || segmen === '.')
  ) {
    throw new Error(
      `Jalur berkas '${jalurRelatif}' melanggar keamanan direktori proyek (jalur absolut atau path traversal).`
    );
  }

  const gabungan = pembaca.gabungJalur(direktoriAkarProyek, jalurNormal);
  const absolut = pembaca.normalisasiJalur(pembaca.jalurAbsolut(gabungan));
  const akarAbsolut = pembaca.normalisasiJalur(pembaca.jalurAbsolut(direktoriAkarProyek));

  const norm = (nilai: string) => nilai.replace(/\\/g, '/').replace(/\/$/, '').toLowerCase();
  const akarNorm = norm(akarAbsolut);
  const absolutNorm = norm(absolut);
  const prefixAkar = akarNorm === '' ? '/' : akarNorm + '/';
  if (absolutNorm !== akarNorm && !absolutNorm.startsWith(prefixAkar)) {
    throw new Error(
      `Berkas '${jalurRelatif}' keluar dari batas direktori proyek '${akarAbsolut}'.`
    );
  }

  // Jangan pernah menulis melalui symbolic link: link pada akar atau salah
  // satu direktori induk dapat mengalihkan penulisan ke luar proyek.
  if (typeof pembaca.apakahSymbolicLink === 'function') {
    const segmen = jalurNormal.split('/');
    // Periksa juga seluruh leluhur akar proyek; akar yang tampak biasa dapat
    // berada di bawah direktori induk yang merupakan symbolic link.
    let leluhur = akarAbsolut;
    while (true) {
      if (pembaca.apakahSymbolicLink(leluhur)) {
        throw new Error(`Akar proyek atau leluhurnya '${leluhur}' merupakan symbolic link.`);
      }
      const induk = pembaca.direktoriDari(leluhur);
      if (induk === leluhur) break;
      leluhur = induk;
    }

    let kandidat = akarAbsolut;
    for (const bagian of segmen) {
      kandidat = pembaca.gabungJalur(kandidat, bagian);
      if (pembaca.apakahSymbolicLink(kandidat)) {
        throw new Error(`Jalur berkas '${jalurRelatif}' melewati symbolic link '${kandidat}'.`);
      }
    }
  }

  return absolut;
}
