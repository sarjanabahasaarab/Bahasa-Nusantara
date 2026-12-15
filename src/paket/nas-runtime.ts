/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Kontrak runtime NAS: verifikasi dulu, baru delegasikan ke host tepercaya.
 */
import { ArchiveBuilder } from '../build/archive-builder';
import { safeFS, safePath } from '../compiler/llvm/node-compat';
import { IzinNAS, ManifestNAS, TargetNAS } from './nas';
import { MetadataTandaTanganNAS, verifikasiTandaTanganNAS } from './nas-signature';
import { ambilKunciPublikTepercayaNAS } from './nas-trust-store';
import { jalurRelatifAman as jalurAman, kunciJalurPortabel } from './nas-path';

export interface KonteksRuntimeNAS {
  direktoriAplikasi: string;
  titikMasuk: string;
  manifest: ManifestNAS;
  izinDisetujui: readonly IzinNAS[];
}
export interface RuntimeHostNAS<T = unknown> {
  target: TargetNAS;
  abi: string;
  jalankan(konteks: KonteksRuntimeNAS): T | Promise<T>;
}
export interface OpsiJalankanNAS {
  /** Jalur trust store lokal; identitas + fingerprint metadata harus terdaftar. */
  lokasiTrustStoreNAS?: string;
  /** Mode kompatibilitas: PEM diberikan secara eksplisit oleh host tepercaya. */
  kunciPublikTepercayaPEM?: string;
  izinDisetujui?: readonly IzinNAS[];
}
export interface HasilJalankanNAS<T = unknown> {
  sukses: boolean;
  hasil?: T;
  manifest?: ManifestNAS;
  pesan: string;
}
const IZIN_NAS_VALID = new Set<IzinNAS>([
  'berkas-baca', 'berkas-tulis', 'jaringan', 'kamera', 'mikrofon', 'lokasi', 'notifikasi',
]);

/** Memastikan manifest hanya meminta izin resmi dan tidak menggandakan permintaan. */
export function validasiDaftarIzinNAS(izin: unknown): string | null {
  if (!Array.isArray(izin)) return 'Daftar izin NAS harus berupa larik.';
  const terlihat = new Set<string>();
  for (const nilai of izin) {
    if (typeof nilai !== 'string' || !IZIN_NAS_VALID.has(nilai as IzinNAS)) {
      return 'Manifest NAS memuat izin yang tidak dikenal: ' + String(nilai) + '.';
    }
    if (terlihat.has(nilai)) return 'Manifest NAS memuat izin duplikat: ' + nilai + '.';
    terlihat.add(nilai);
  }
  return null;
}


function hash(bytes: Uint8Array): string {
  return ArchiveBuilder.computeSha256(bytes);
}

/** Tidak menjalankan shell/biner secara langsung; delegasi hanya ke adaptor runtime terdaftar. */
export async function jalankanPaketNAS<T = unknown>(
  direktoriAplikasi: string,
  runtime: RuntimeHostNAS<T>,
  opsi: OpsiJalankanNAS,
): Promise<HasilJalankanNAS<T>> {
  try {
    if (!opsi || (!opsi.lokasiTrustStoreNAS?.trim() && !opsi.kunciPublikTepercayaPEM?.trim())) {
      throw new Error('Runtime NAS wajib menerima trust store atau kunci publik penerbit tepercaya.');
    }
    if (opsi.lokasiTrustStoreNAS?.trim() && opsi.kunciPublikTepercayaPEM?.trim()) {
      throw new Error('Pilih satu sumber kepercayaan: trust store NAS atau PEM eksplisit, bukan keduanya.');
    }
    if (!runtime || typeof runtime.jalankan !== 'function' || !runtime.abi) throw new Error('Runtime host NAS tidak lengkap.');
    const root = safePath.resolve(direktoriAplikasi);
    const rootStat = safeFS.lstatSync(root);
    if (!rootStat || !rootStat.isDirectory() || rootStat.isSymbolicLink()) throw new Error('Direktori aplikasi NAS tidak valid.');
    const manifestPath = safePath.join(root, 'manifest.nas.json');
    const signaturePath = safePath.join(root, 'signature.nas.json');
    const manifestStat = safeFS.lstatSync(manifestPath);
    const signatureStat = safeFS.lstatSync(signaturePath);
    if (!manifestStat || !manifestStat.isFile() || manifestStat.isSymbolicLink() ||
        !signatureStat || !signatureStat.isFile() || signatureStat.isSymbolicLink()) {
      throw new Error('Manifest atau tanda tangan paket NAS hilang atau bukan berkas biasa.');
    }
    const manifestText = safeFS.readFileSync(manifestPath);
    const manifest = JSON.parse(manifestText) as ManifestNAS;
    const metadata = JSON.parse(safeFS.readFileSync(signaturePath)) as MetadataTandaTanganNAS;
    let kunciVerifikasi = opsi.kunciPublikTepercayaPEM;
    if (opsi.lokasiTrustStoreNAS) {
      const hasilKepercayaan = ambilKunciPublikTepercayaNAS(
        opsi.lokasiTrustStoreNAS, metadata.idPenerbit, metadata.sidikJariKunci,
      );
      if (!hasilKepercayaan.tepercaya || !hasilKepercayaan.kunciPublikPEM) {
        throw new Error('Paket NAS ditolak oleh trust store: ' + hasilKepercayaan.pesan);
      }
      if (hasilKepercayaan.kunciPublikPEM !== metadata.kunciPublikPEM) {
        throw new Error('Kunci pada metadata paket tidak sama dengan kunci penerbit yang terdaftar di trust store.');
      }
      kunciVerifikasi = hasilKepercayaan.kunciPublikPEM;
    }
    const verifikasi = verifikasiTandaTanganNAS(metadata, manifestText, kunciVerifikasi);
    if (!verifikasi.valid || !verifikasi.tepercaya) throw new Error('Paket NAS tidak dipercaya: ' + verifikasi.pesan);
    if (manifest.format !== 'NUSANTARA-APP' || manifest.versiFormat !== 1) throw new Error('Versi manifest NAS tidak didukung.');
    if (manifest.target !== runtime.target && manifest.target !== 'lintas-platform') {
      throw new Error('Target paket ' + manifest.target + ' tidak cocok dengan runtime ' + runtime.target + '.');
    }
    if (!manifest.abi || manifest.abi !== runtime.abi) {
      throw new Error('ABI paket ' + (manifest.abi || '(tidak ditentukan)') + ' tidak cocok dengan runtime ' + runtime.abi + '.');
    }
    if (!Array.isArray(manifest.berkas) || !Array.isArray(manifest.izin) || !jalurAman(manifest.titikMasuk) || !manifest.berkas.length) {
      throw new Error('Struktur manifest atau titik masuk NAS tidak valid.');
    }
    const daftar = new Set<string>();
    const daftarPortabel = new Set<string>();
    for (const item of manifest.berkas) {
      if (!item || !jalurAman(item.jalur) || daftar.has(item.jalur)) throw new Error('Jalur berkas manifest tidak aman atau duplikat.');
      const kunciPortabel = kunciJalurPortabel(item.jalur);
      if (daftarPortabel.has(kunciPortabel)) throw new Error('Jalur berkas manifest bertabrakan setelah normalisasi lintas platform.');
      daftar.add(item.jalur);
      daftarPortabel.add(kunciPortabel);
      const bagian = item.jalur.split('/');
      let induk = root;
      for (const nama of bagian.slice(0, -1)) {
        induk = safePath.join(induk, nama);
        const statInduk = safeFS.lstatSync(induk);
        if (!statInduk || !statInduk.isDirectory() || statInduk.isSymbolicLink()) {
          throw new Error('Direktori induk payload tidak aman: ' + item.jalur);
        }
      }
      const file = safePath.join(root, item.jalur);
      const stat = safeFS.lstatSync(file);
      if (!stat || !stat.isFile() || stat.isSymbolicLink()) throw new Error('Berkas aplikasi hilang atau bukan berkas biasa: ' + item.jalur);
      const bytes = safeFS.readFileBufferSync(file);
      if (bytes.length !== item.ukuran || hash(bytes) !== item.sha256) throw new Error('Integritas berkas runtime gagal: ' + item.jalur);
    }
    if (!daftar.has(manifest.titikMasuk)) throw new Error('Titik masuk tidak tercantum pada manifest.');
    const galatIzin = validasiDaftarIzinNAS(manifest.izin);
    if (galatIzin) throw new Error(galatIzin);
    // Daftar persetujuan berasal dari kebijakan host/UI, bukan dari manifest aplikasi.
    // Tolak input rusak agar kontrak capability tetap eksplisit dan deterministik.
    const galatPersetujuan = validasiDaftarIzinNAS(opsi.izinDisetujui ?? []);
    if (galatPersetujuan) throw new Error('Daftar izin yang disetujui tidak valid: ' + galatPersetujuan);
    const disetujui = new Set(opsi.izinDisetujui ?? []);
    const belumDisetujui = manifest.izin.filter(izin => !disetujui.has(izin));
    if (belumDisetujui.length) throw new Error('Izin aplikasi belum disetujui: ' + belumDisetujui.join(', ') + '.');
    const hasil = await runtime.jalankan({
      direktoriAplikasi: root,
      titikMasuk: safePath.join(root, manifest.titikMasuk),
      manifest,
      izinDisetujui: manifest.izin.filter(izin => disetujui.has(izin)),
    });
    return { sukses: true, hasil, manifest, pesan: 'Runtime ' + runtime.abi + ' berhasil menjalankan ' + manifest.nama + '.' };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  }
}
