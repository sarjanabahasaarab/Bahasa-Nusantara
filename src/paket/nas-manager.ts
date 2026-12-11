/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Manajer inventaris aplikasi NAS yang telah dipasang.
 * Pemindaian dibatasi pada satu tingkat direktori dan hanya membaca manifest.
 */
import { safeFS, safePath } from '../compiler/llvm/node-compat';
import { ArchiveBuilder } from '../build/archive-builder';
import type { ManifestNAS, TargetNAS } from './nas';
import { daftarRiwayatVersiNAS } from './nas-history';

export interface AplikasiNASTerpasang {
  id: string;
  nama: string;
  versi: string;
  target: TargetNAS;
  abi?: string;
  titikMasuk: string;
  izin: string[];
  direktori: string;
}

export interface HasilDaftarAplikasiNAS {
  sukses: boolean;
  direktori: string;
  aplikasi: AplikasiNASTerpasang[];
  temuan: string[];
  pesan: string;
}

const TARGET_DITERIMA = new Set<TargetNAS>([
  'pc-x86_64',
  'pc-arm64',
  'mobile-arm64',
  'lintas-platform',
  'sumber-nusantara',
]);

function manifestTerbaca(value: unknown): value is ManifestNAS {
  if (!value || typeof value !== 'object') return false;
  const m = value as Partial<ManifestNAS>;
  return m.format === 'NUSANTARA-APP'
    && m.versiFormat === 1
    && typeof m.id === 'string'
    && /^[a-z0-9][a-z0-9._-]{0,119}$/i.test(m.id)
    && typeof m.nama === 'string'
    && m.nama.trim().length > 0
    && m.nama.length <= 120
    && typeof m.versi === 'string'
    && /^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?$/.test(m.versi)
    && typeof m.target === 'string'
    && TARGET_DITERIMA.has(m.target as TargetNAS)
    && typeof m.titikMasuk === 'string'
    && Array.isArray(m.izin)
    && m.izin.every(i => typeof i === 'string')
    && Array.isArray(m.berkas);
}

/**
 * Menampilkan aplikasi NAS dalam direktori induk instalasi.
 * Hanya direktori anak langsung yang memiliki manifest NAS valid yang ditampilkan.
 * Tautan simbolik, manifest terlalu besar, dan manifest rusak dilewati serta dilaporkan.
 */
export function daftarAplikasiNAS(direktoriAplikasi: string): HasilDaftarAplikasiNAS {
  const root = safePath.resolve(direktoriAplikasi);
  const aplikasi: AplikasiNASTerpasang[] = [];
  const temuan: string[] = [];

  try {
    const rootStat = safeFS.lstatSync(root);
    if (!rootStat || !rootStat.isDirectory() || rootStat.isSymbolicLink()) {
      throw new Error('Lokasi aplikasi harus berupa direktori nyata, bukan tautan simbolik.');
    }

    for (const namaAnak of safeFS.readdirSync(root).sort()) {
      const direktori = safePath.join(root, namaAnak);
      try {
        const statAnak = safeFS.lstatSync(direktori);
        if (!statAnak || !statAnak.isDirectory() || statAnak.isSymbolicLink()) continue;

        const jalurManifest = safePath.join(direktori, 'manifest.nas.json');
        if (!safeFS.existsSync(jalurManifest)) continue;
        const statManifest = safeFS.lstatSync(jalurManifest);
        if (!statManifest || !statManifest.isFile() || statManifest.isSymbolicLink() || statManifest.size > 1024 * 1024) {
          temuan.push(`Manifest tidak aman atau melebihi 1 MiB: ${namaAnak}`);
          continue;
        }

        const manifest = JSON.parse(safeFS.readFileSync(jalurManifest)) as unknown;
        if (!manifestTerbaca(manifest)) {
          temuan.push(`Manifest NAS tidak valid: ${namaAnak}`);
          continue;
        }

        aplikasi.push({
          id: manifest.id,
          nama: manifest.nama,
          versi: manifest.versi,
          target: manifest.target,
          abi: manifest.abi,
          titikMasuk: manifest.titikMasuk,
          izin: [...manifest.izin],
          direktori,
        });
      } catch (error: any) {
        temuan.push(`${namaAnak}: ${error?.message || String(error)}`);
      }
    }

    aplikasi.sort((a, b) => a.nama.localeCompare(b.nama, 'id') || a.id.localeCompare(b.id));
    return {
      sukses: true,
      direktori: root,
      aplikasi,
      temuan,
      pesan: aplikasi.length
        ? `Ditemukan ${aplikasi.length} aplikasi NAS terpasang.`
        : 'Belum ada aplikasi NAS terpasang pada direktori ini.',
    };
  } catch (error: any) {
    return {
      sukses: false,
      direktori: root,
      aplikasi: [],
      temuan,
      pesan: error?.message || String(error),
    };
  }
}


export interface HasilAuditInstalasiNAS {
  sukses: boolean;
  valid: boolean;
  direktori: string;
  id?: string;
  versi?: string;
  jumlahBerkasDiperiksa: number;
  temuan: string[];
  pesan: string;
}

function jalurManifestAman(jalur: string): boolean {
  if (typeof jalur !== 'string' || !jalur || jalur.startsWith('/') || jalur.includes('\\') ||
      /^[A-Za-z]:/.test(jalur) || /[\u0000-\u001f\u007f]/.test(jalur)) return false;
  return jalur.split('/').every(bagian => {
    if (!bagian || bagian === '.' || bagian === '..' || /[<>:"|?*]/.test(bagian) || /[. ]$/.test(bagian)) return false;
    const dasar = bagian.split('.')[0].toUpperCase();
    return !/^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])$/.test(dasar);
  });
}
function kunciJalurPortabel(jalur: string): string {
  return jalur.split('/').map(b => b.normalize('NFC').toLowerCase()).join('/');
}
/** Memeriksa integritas isi instalasi terhadap ukuran dan SHA-256 di manifest. */
export function periksaIntegritasInstalasiNAS(direktoriTerpasang: string): HasilAuditInstalasiNAS {
  const root = safePath.resolve(direktoriTerpasang);
  const temuan: string[] = [];
  let jumlahBerkasDiperiksa = 0;
  try {
    const rootStat = safeFS.lstatSync(root);
    if (!rootStat || !rootStat.isDirectory() || rootStat.isSymbolicLink()) {
      throw new Error('Direktori instalasi harus berupa direktori nyata, bukan tautan simbolik.');
    }
    const manifestPath = safePath.join(root, 'manifest.nas.json');
    const manifestStat = safeFS.lstatSync(manifestPath);
    if (!manifestStat || !manifestStat.isFile() || manifestStat.isSymbolicLink() || manifestStat.size > 1024 * 1024) {
      throw new Error('Manifest instalasi NAS hilang atau tidak aman.');
    }
    const manifest = JSON.parse(safeFS.readFileSync(manifestPath)) as unknown;
    if (!manifestTerbaca(manifest)) throw new Error('Manifest NAS tidak valid.');
    const namaDilihat = new Set<string>();
    const namaPortabelDilihat = new Set<string>();
    for (const entri of manifest.berkas) {
      if (!entri || typeof entri !== 'object' ||
          typeof entri.jalur !== 'string' || !jalurManifestAman(entri.jalur) ||
          !Number.isSafeInteger(entri.ukuran) || entri.ukuran < 0 ||
          typeof entri.sha256 !== 'string' || !/^[a-f0-9]{64}$/i.test(entri.sha256)) {
        temuan.push('Entri manifest memiliki jalur, ukuran, atau hash yang tidak valid.');
        continue;
      }
      const kunciPortabel = kunciJalurPortabel(entri.jalur);
      if (namaDilihat.has(entri.jalur) || namaPortabelDilihat.has(kunciPortabel) || entri.jalur === 'manifest.nas.json') {
        temuan.push('Jalur berkas duplikat atau bertabrakan setelah normalisasi lintas platform: ' + entri.jalur);
        continue;
      }
      namaDilihat.add(entri.jalur);
      namaPortabelDilihat.add(kunciPortabel);
      const bagian = entri.jalur.split('/');
      let absolut = root;
      let aman = true;
      for (let i = 0; i < bagian.length; i++) {
        absolut = safePath.join(absolut, bagian[i]);
        let stat: ReturnType<typeof safeFS.lstatSync>;
        try { stat = safeFS.lstatSync(absolut); }
        catch (error: any) {
          temuan.push('Berkas instalasi hilang: ' + entri.jalur);
          aman = false;
          break;
        }
        if (!stat || stat.isSymbolicLink() || (i < bagian.length - 1 ? !stat.isDirectory() : !stat.isFile())) {
          temuan.push('Jalur instalasi berisi tautan simbolik atau tipe berkas tidak aman: ' + entri.jalur);
          aman = false;
          break;
        }
      }
      if (!aman) continue;
      const stat = safeFS.lstatSync(absolut);
      if (!stat || stat.size !== entri.ukuran) {
        temuan.push('Ukuran berkas tidak cocok: ' + entri.jalur);
        continue;
      }
      const bytes = safeFS.readFileBufferSync(absolut);
      if (ArchiveBuilder.computeSha256(bytes) !== entri.sha256.toLowerCase()) {
        temuan.push('Hash SHA-256 tidak cocok: ' + entri.jalur);
        continue;
      }
      jumlahBerkasDiperiksa++;
    }
    // Pastikan direktori tidak memuat payload asing atau tautan simbolik tersembunyi.
    const berkasDiizinkan = new Set<string>([
      'manifest.nas.json',
      ...manifest.berkas.filter(entri => entri && typeof entri.jalur === 'string').map(entri => entri.jalur),
      'signature.nas.json',
    ]);
    const periksaPohon = (direktori: string, awalan: string): void => {
      for (const nama of safeFS.readdirSync(direktori)) {
        const relatif = awalan ? awalan + '/' + nama : nama;
        const absolut = safePath.join(direktori, nama);
        const stat = safeFS.lstatSync(absolut);
        if (!stat || stat.isSymbolicLink()) {
          temuan.push('Tautan simbolik atau entri tidak aman ditemukan: ' + relatif);
          continue;
        }
        if (stat.isDirectory()) {
          periksaPohon(absolut, relatif);
        } else if (!stat.isFile()) {
          temuan.push('Tipe entri tidak didukung dalam instalasi: ' + relatif);
        } else if (!berkasDiizinkan.has(relatif)) {
          temuan.push('Berkas tambahan tidak tercantum dalam manifest: ' + relatif);
        }
      }
    };
    periksaPohon(root, '');
    const valid = temuan.length === 0 && jumlahBerkasDiperiksa === manifest.berkas.length;
    return {
      sukses: true, valid, direktori: root, id: manifest.id, versi: manifest.versi,
      jumlahBerkasDiperiksa, temuan,
      pesan: valid
        ? 'Integritas instalasi NAS valid: ' + jumlahBerkasDiperiksa + ' berkas telah diverifikasi.'
        : 'Integritas instalasi NAS bermasalah: ' + temuan.length + ' temuan.',
    };
  } catch (error: any) {
    return {
      sukses: false, valid: false, direktori: root, jumlahBerkasDiperiksa, temuan,
      pesan: error?.message || String(error),
    };
  }
}


export interface StatusKesehatanAplikasiNAS {
  id: string;
  nama: string;
  versi: string;
  direktori: string;
  sehat: boolean;
  jumlahBerkasDiperiksa: number;
  temuan: string[];
  versiCadangan: string[];
  tindakanDisarankan: 'tidak-ada' | 'periksa-snapshot' | 'pulihkan-versi';
}

export interface HasilStatusKesehatanNAS {
  sukses: boolean;
  direktori: string;
  aplikasi: StatusKesehatanAplikasiNAS[];
  temuan: string[];
  pesan: string;
}

/**
 * Menggabungkan inventaris, audit isi instalasi, dan daftar snapshot.
 * Fungsi ini hanya membaca data; tidak mengubah atau memulihkan aplikasi otomatis.
 */
export function periksaKesehatanAplikasiNAS(direktoriAplikasi: string): HasilStatusKesehatanNAS {
  const inventaris = daftarAplikasiNAS(direktoriAplikasi);
  if (!inventaris.sukses) {
    return { sukses: false, direktori: inventaris.direktori, aplikasi: [], temuan: inventaris.temuan, pesan: inventaris.pesan };
  }
  const aplikasi: StatusKesehatanAplikasiNAS[] = [];
  const temuan = [...inventaris.temuan];
  for (const item of inventaris.aplikasi) {
    const audit = periksaIntegritasInstalasiNAS(item.direktori);
    const riwayat = daftarRiwayatVersiNAS(item.direktori);
    const versiCadangan = riwayat.sukses
      ? riwayat.riwayat.filter(x => x.versi !== item.versi).map(x => x.versi)
      : [];
    const temuanAplikasi = [...audit.temuan];
    if (!audit.sukses || !audit.valid) {
      if (!audit.pesan) temuanAplikasi.push('Audit integritas tidak dapat diselesaikan.');
    }
    if (!riwayat.sukses) temuanAplikasi.push('Riwayat snapshot tidak dapat dibaca: ' + riwayat.pesan);
    const sehat = audit.sukses && audit.valid;
    aplikasi.push({
      id: item.id, nama: item.nama, versi: item.versi, direktori: item.direktori,
      sehat, jumlahBerkasDiperiksa: audit.jumlahBerkasDiperiksa,
      temuan: temuanAplikasi, versiCadangan,
      tindakanDisarankan: sehat ? 'tidak-ada' : versiCadangan.length ? 'pulihkan-versi' : 'periksa-snapshot',
    });
  }
  const tidakSehat = aplikasi.filter(x => !x.sehat).length;
  return {
    sukses: true, direktori: inventaris.direktori, aplikasi, temuan,
    pesan: aplikasi.length
      ? tidakSehat
        ? `Pemeriksaan selesai: ${tidakSehat} dari ${aplikasi.length} aplikasi memerlukan perhatian.`
        : `Semua ${aplikasi.length} aplikasi lolos audit integritas.`
      : 'Belum ada aplikasi NAS terpasang.',
  };
}
