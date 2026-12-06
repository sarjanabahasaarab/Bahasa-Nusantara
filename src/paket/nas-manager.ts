/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Manajer inventaris aplikasi NAS yang telah dipasang.
 * Pemindaian dibatasi pada satu tingkat direktori dan hanya membaca manifest.
 */
import { safeFS, safePath } from '../compiler/llvm/node-compat';
import type { ManifestNAS, TargetNAS } from './nas';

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
    && /^(0|[1-9]\\d*)\\.(0|[1-9]\\d*)\\.(0|[1-9]\\d*)(?:-[0-9A-Za-z.-]+)?(?:\\+[0-9A-Za-z.-]+)?$/.test(m.versi)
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
