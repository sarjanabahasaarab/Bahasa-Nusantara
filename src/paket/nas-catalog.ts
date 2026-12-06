/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Indeks katalog lokal paket aplikasi NUSANTARA (.NAS).
 * Pemindaian hanya membaca paket; tidak memasang atau menjalankan aplikasi.
 */
import { safeFS, safePath } from '../compiler/llvm/node-compat';
import { periksaPaketNAS, type ManifestNAS } from './nas';

export interface EntriKatalogNAS {
  id: string;
  nama: string;
  versi: string;
  target: ManifestNAS['target'];
  abi?: string;
  izin: string[];
  jalur: string;
  ukuranByte: number;
  ditandatangani: boolean;
  penerbit?: string;
  tepercaya?: boolean;
}

export interface HasilKatalogNAS {
  sukses: boolean;
  direktori: string;
  paket: EntriKatalogNAS[];
  temuan: string[];
  pesan: string;
}

export interface OpsiKatalogNAS {
  wajibDitandatangani?: boolean;
  kunciPublikTepercayaPEM?: string;
  batasPaketByte?: number;
}

/**
 * Memindai paket .NAS pada satu direktori katalog.
 * Paket rusak, tautan simbolik, dan duplikasi identitas-versi dilaporkan.
 * Katalog tidak mengeksekusi kode dan tidak mengubah sistem.
 */
export function daftarKatalogNAS(
  direktoriKatalog: string,
  opsi: OpsiKatalogNAS = {},
): HasilKatalogNAS {
  const root = safePath.resolve(direktoriKatalog);
  const paket: EntriKatalogNAS[] = [];
  const temuan: string[] = [];
  const batas = opsi.batasPaketByte ?? 257 * 1024 * 1024;
  try {
    const rootStat = safeFS.lstatSync(root);
    if (!rootStat || !rootStat.isDirectory() || rootStat.isSymbolicLink()) {
      throw new Error('Direktori katalog NAS harus berupa direktori nyata, bukan tautan simbolik.');
    }

    for (const nama of safeFS.readdirSync(root).sort()) {
      if (!nama.toLowerCase().endsWith('.nas')) continue;
      const jalur = safePath.join(root, nama);
      try {
        const stat = safeFS.lstatSync(jalur);
        if (!stat || !stat.isFile() || stat.isSymbolicLink()) {
          temuan.push('Paket bukan berkas reguler atau merupakan tautan simbolik: ' + nama);
          continue;
        }
        if (!Number.isSafeInteger(batas) || batas <= 0 || stat.size > batas) {
          temuan.push('Ukuran paket melewati batas katalog: ' + nama);
          continue;
        }
        const hasil = periksaPaketNAS(jalur, {
          wajibDitandatangani: opsi.wajibDitandatangani,
          kunciPublikTepercayaPEM: opsi.kunciPublikTepercayaPEM,
        });
        if (!hasil.sukses || !hasil.manifest) {
          temuan.push('Paket NAS tidak valid (' + nama + '): ' + hasil.pesan);
          continue;
        }
        paket.push({
          id: hasil.manifest.id,
          nama: hasil.manifest.nama,
          versi: hasil.manifest.versi,
          target: hasil.manifest.target,
          abi: hasil.manifest.abi,
          izin: [...hasil.manifest.izin],
          jalur,
          ukuranByte: stat.size,
          ditandatangani: Boolean(hasil.ditandatangani),
          penerbit: hasil.penerbit,
          tepercaya: hasil.tepercaya,
        });
      } catch (error: any) {
        temuan.push(nama + ': ' + (error?.message || String(error)));
      }
    }

    const identitas = new Set<string>();
    const unik: EntriKatalogNAS[] = [];
    for (const item of paket) {
      const kunci = item.id + '@' + item.versi;
      if (identitas.has(kunci)) {
        temuan.push('Paket duplikat untuk identitas dan versi yang sama: ' + kunci);
        continue;
      }
      identitas.add(kunci);
      unik.push(item);
    }
    unik.sort((a, b) => a.nama.localeCompare(b.nama, 'id') || a.versi.localeCompare(b.versi, 'en', { numeric: true }));
    return {
      sukses: true,
      direktori: root,
      paket: unik,
      temuan,
      pesan: 'Katalog NAS memuat ' + unik.length + ' paket valid' + (temuan.length ? ' dan ' + temuan.length + ' temuan.' : '.'),
    };
  } catch (error: any) {
    return { sukses: false, direktori: root, paket: [], temuan, pesan: error?.message || String(error) };
  }
}
