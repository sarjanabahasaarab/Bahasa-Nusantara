/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Riwayat versi lokal untuk paket aplikasi NUSANTARA (.NAS).
 * Arsip riwayat disimpan di luar direktori instalasi aplikasi.
 */
import { ArchiveBuilder } from '../build/archive-builder';
import { safeFS, safePath } from '../compiler/llvm/node-compat';
import { ManifestNAS, HasilNAS, periksaPaketNAS } from './nas';

export interface VersiRiwayatNAS {
  id: string;
  nama: string;
  versi: string;
  arsip: string;
  ukuranByte: number;
}

export interface HasilRiwayatNAS {
  sukses: boolean;
  riwayat: VersiRiwayatNAS[];
  pesan: string;
}

function jalurAman(jalur: string): boolean {
  return Boolean(jalur) && !jalur.startsWith('/') && !jalur.includes('\\') &&
    !/^[A-Za-z]:/.test(jalur) &&
    jalur.split('/').every(bagian => bagian.length > 0 && bagian !== '.' && bagian !== '..');
}

function bacaManifest(direktori: string): ManifestNAS {
  const root = safePath.resolve(direktori);
  const rootStat = safeFS.lstatSync(root);
  if (!rootStat || !rootStat.isDirectory() || rootStat.isSymbolicLink()) {
    throw new Error('Direktori instalasi NAS tidak valid.');
  }
  const manifestPath = safePath.join(root, 'manifest.nas.json');
  const stat = safeFS.lstatSync(manifestPath);
  if (!stat || !stat.isFile() || stat.isSymbolicLink() || stat.size > 1024 * 1024) {
    throw new Error('Manifest instalasi NAS hilang atau tidak aman.');
  }
  const manifest = JSON.parse(safeFS.readFileSync(manifestPath)) as ManifestNAS;
  if (manifest.format !== 'NUSANTARA-APP' || manifest.versiFormat !== 1 ||
      typeof manifest.id !== 'string' || !/^[a-z0-9][a-z0-9._-]{0,119}$/i.test(manifest.id) ||
      typeof manifest.nama !== 'string' || typeof manifest.versi !== 'string' ||
      !/^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?$/.test(manifest.versi) ||
      !Array.isArray(manifest.berkas) || !manifest.berkas.length) {
    throw new Error('Identitas atau daftar berkas manifest NAS tidak valid.');
  }
  return manifest;
}

/** Menolak direktori riwayat yang diarahkan melalui tautan simbolik. */
function lstatOpsionalRiwayat(jalur: string): ReturnType<typeof safeFS.lstatSync> | undefined {
  try {
    return safeFS.lstatSync(jalur);
  } catch (error: any) {
    if (error?.code === 'ENOENT') return undefined;
    throw error;
  }
}

function pastikanDirektoriRiwayatAman(root: string, id: string, buat: boolean): string | undefined {
  const dasar = safePath.join(safePath.dirname(root), '.nusantara-nas-history');
  let statDasar = lstatOpsionalRiwayat(dasar);
  if (!statDasar) {
    if (!buat) return undefined;
    safeFS.mkdirSync(dasar);
    statDasar = lstatOpsionalRiwayat(dasar);
  }
  if (!statDasar || !statDasar.isDirectory() || statDasar.isSymbolicLink()) {
    throw new Error('Direktori induk riwayat NAS tidak aman.');
  }

  const folder = safePath.join(dasar, id);
  let statFolder = lstatOpsionalRiwayat(folder);
  if (!statFolder) {
    if (!buat) return undefined;
    safeFS.mkdirSync(folder);
    statFolder = lstatOpsionalRiwayat(folder);
  }
  if (!statFolder || !statFolder.isDirectory() || statFolder.isSymbolicLink()) {
    throw new Error('Direktori riwayat NAS tidak aman.');
  }
  return folder;
}


/** Memastikan pohon hasil ekstraksi sama persis dengan manifest sebelum aktivasi. */
function verifikasiDirektoriPemulihan(root: string, harapan: ManifestNAS): void {
  const rootStat = safeFS.lstatSync(root);
  if (!rootStat || !rootStat.isDirectory() || rootStat.isSymbolicLink()) {
    throw new Error('Direktori staging hasil pemulihan tidak aman.');
  }
  const manifestPath = safePath.join(root, 'manifest.nas.json');
  const manifestStat = safeFS.lstatSync(manifestPath);
  if (!manifestStat || !manifestStat.isFile() || manifestStat.isSymbolicLink() || manifestStat.size > 1024 * 1024) {
    throw new Error('Manifest staging hasil pemulihan hilang atau tidak aman.');
  }
  const manifest = JSON.parse(safeFS.readFileSync(manifestPath)) as ManifestNAS;
  if (manifest.format !== 'NUSANTARA-APP' || manifest.versiFormat !== 1 ||
      manifest.id !== harapan.id || manifest.versi !== harapan.versi ||
      manifest.target !== harapan.target || (manifest.abi || '') !== (harapan.abi || '') ||
      !Array.isArray(manifest.berkas)) {
    throw new Error('Identitas manifest staging tidak cocok dengan snapshot yang diverifikasi.');
  }

  const diizinkan = new Set<string>(['manifest.nas.json']);
  const direktoriDiizinkan = new Set<string>();
  for (const item of manifest.berkas) {
    if (!item || !jalurAman(item.jalur) || diizinkan.has(item.jalur) ||
        !Number.isSafeInteger(item.ukuran) || item.ukuran < 0 ||
        typeof item.sha256 !== 'string' || !/^[a-f0-9]{64}$/i.test(item.sha256)) {
      throw new Error('Manifest staging memuat entri berkas yang tidak valid.');
    }
    diizinkan.add(item.jalur);
    const bagian = item.jalur.split('/');
    for (let i = 1; i < bagian.length; i++) direktoriDiizinkan.add(bagian.slice(0, i).join('/'));
    let absolut = root;
    for (let i = 0; i < bagian.length; i++) {
      absolut = safePath.join(absolut, bagian[i]);
      const stat = safeFS.lstatSync(absolut);
      if (!stat || stat.isSymbolicLink() ||
          (i < bagian.length - 1 ? !stat.isDirectory() : !stat.isFile())) {
        throw new Error('Jalur berkas hasil pemulihan tidak aman: ' + item.jalur);
      }
    }
    const bytes = safeFS.readFileBufferSync(absolut);
    if (bytes.length !== item.ukuran || ArchiveBuilder.computeSha256(bytes) !== item.sha256.toLowerCase()) {
      throw new Error('Integritas berkas hasil pemulihan tidak cocok: ' + item.jalur);
    }
  }

  const signature = lstatOpsionalRiwayat(safePath.join(root, 'signature.nas.json'));
  if (signature) {
    if (!signature.isFile() || signature.isSymbolicLink() || signature.size > 64 * 1024) {
      throw new Error('Berkas tanda tangan staging tidak aman.');
    }
    diizinkan.add('signature.nas.json');
  }
  const scan = (dir: string, prefix: string): void => {
    for (const nama of safeFS.readdirSync(dir)) {
      const relatif = prefix ? prefix + '/' + nama : nama;
      const absolut = safePath.join(dir, nama);
      const stat = safeFS.lstatSync(absolut);
      if (!stat || stat.isSymbolicLink()) throw new Error('Tautan simbolik atau entri tidak aman pada staging: ' + relatif);
      if (stat.isDirectory()) {
        if (!direktoriDiizinkan.has(relatif)) throw new Error('Direktori asing pada staging: ' + relatif);
        scan(absolut, relatif);
      } else if (!stat.isFile() || !diizinkan.has(relatif)) {
        throw new Error('Berkas asing atau tipe entri tidak didukung pada staging: ' + relatif);
      }
    }
  };
  scan(root, '');
}

/** Membuat snapshot arsip dari instalasi aktif tanpa mengubah direktori aplikasi. */
export function simpanRiwayatVersiNAS(
  direktoriTerpasang: string,
  opsi: { gunakanJikaSudahAda?: boolean } = {},
): HasilNAS {
  try {
    const root = safePath.resolve(direktoriTerpasang);
    const manifest = bacaManifest(root);
    const entri: Array<{ name: string; content: string | Uint8Array; mode?: number }> = [];
    const namaTerlihat = new Set<string>(['manifest.nas.json']);
    entri.push({ name: 'manifest.nas.json', content: safeFS.readFileSync(safePath.join(root, 'manifest.nas.json')) });
    for (const item of manifest.berkas) {
      if (!item || !jalurAman(item.jalur) || namaTerlihat.has(item.jalur)) {
        throw new Error('Daftar berkas manifest memuat jalur tidak aman atau duplikat.');
      }
      namaTerlihat.add(item.jalur);
      const file = safePath.join(root, item.jalur);
      const stat = safeFS.lstatSync(file);
      if (!stat || !stat.isFile() || stat.isSymbolicLink()) throw new Error('Berkas aplikasi hilang atau bukan berkas biasa: ' + item.jalur);
      const bytes = safeFS.readFileBufferSync(file);
      if (bytes.length !== item.ukuran || ArchiveBuilder.computeSha256(bytes) !== item.sha256) {
        throw new Error('Integritas berkas gagal saat membuat snapshot: ' + item.jalur);
      }
      entri.push({ name: item.jalur, content: bytes, mode: stat.mode & 0o777 });
    }
    const signaturePath = safePath.join(root, 'signature.nas.json');
    try {
      const signatureStat = safeFS.lstatSync(signaturePath);
      if (signatureStat) {
        if (!signatureStat.isFile() || signatureStat.isSymbolicLink() || signatureStat.size > 64 * 1024) {
          throw new Error('Berkas tanda tangan NAS tidak aman.');
        }
        entri.push({ name: 'signature.nas.json', content: safeFS.readFileSync(signaturePath) });
      }
    } catch (error: any) {
      if (error?.code !== 'ENOENT') throw error;
    }
    const arsip = ArchiveBuilder.createZip(entri);
    const folder = pastikanDirektoriRiwayatAman(root, manifest.id, true)!;
    const tujuan = safePath.join(folder, manifest.versi + '.nas');
    if (safeFS.existsSync(tujuan)) {
      if (!opsi.gunakanJikaSudahAda) throw new Error('Snapshot versi ini sudah tersedia; snapshot lama tidak ditimpa.');
      const statLama = safeFS.lstatSync(tujuan);
      if (!statLama || !statLama.isFile() || statLama.isSymbolicLink() || statLama.size > 257 * 1024 * 1024) {
        throw new Error('Snapshot versi yang sudah ada tidak aman.');
      }
      const validLama = periksaPaketNAS(tujuan);
      if (!validLama.sukses || validLama.manifest?.id !== manifest.id || validLama.manifest?.versi !== manifest.versi) {
        throw new Error('Snapshot versi yang sudah ada tidak valid; tidak akan ditimpa.');
      }
      return { sukses: true, jalur: tujuan, manifest, jumlahBerkas: manifest.berkas.length, ukuranByte: statLama.size, pesan: 'Snapshot versi ' + manifest.versi + ' yang sudah ada digunakan kembali.' };
    }
    // Direktori unik dan eksklusif mencegah penyerang mempersiapkan symlink
    // pada nama sementara tetap tujuan + '.tmp'.
    const direktoriSementara = safeFS.mkdtempSync(safePath.join(folder, '.nusantara-nas-history-tmp-'));
    const sementara = safePath.join(direktoriSementara, 'snapshot.nas');
    try {
      safeFS.writeFileSync(sementara, arsip);
      const valid = periksaPaketNAS(sementara);
      if (!valid.sukses || valid.manifest?.id !== manifest.id || valid.manifest?.versi !== manifest.versi) {
        throw new Error('Snapshot riwayat gagal diverifikasi: ' + valid.pesan);
      }
      safeFS.renameSync(sementara, tujuan);
    } finally {
      safeFS.rmSync(direktoriSementara, { recursive: true, force: true });
    }
    return { sukses: true, jalur: tujuan, manifest, jumlahBerkas: manifest.berkas.length, ukuranByte: arsip.length, pesan: 'Snapshot versi ' + manifest.versi + ' berhasil disimpan.' };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  }
}

/** Menampilkan snapshot yang valid untuk satu aplikasi terpasang. */
export function daftarRiwayatVersiNAS(direktoriTerpasang: string): HasilRiwayatNAS {
  try {
    const root = safePath.resolve(direktoriTerpasang);
    const manifest = bacaManifest(root);
    const folder = pastikanDirektoriRiwayatAman(root, manifest.id, false);
    if (!folder) return { sukses: true, riwayat: [], pesan: 'Belum ada riwayat versi NAS.' };
    const riwayat: VersiRiwayatNAS[] = [];
    for (const nama of safeFS.readdirSync(folder).sort()) {
      if (!nama.endsWith('.nas')) continue;
      const file = safePath.join(folder, nama);
      const stat = safeFS.lstatSync(file);
      if (!stat || !stat.isFile() || stat.isSymbolicLink() || stat.size > 257 * 1024 * 1024) continue;
      const valid = periksaPaketNAS(file);
      if (!valid.sukses || !valid.manifest || valid.manifest.id !== manifest.id) continue;
      riwayat.push({ id: valid.manifest.id, nama: valid.manifest.nama, versi: valid.manifest.versi, arsip: file, ukuranByte: stat.size });
    }
    riwayat.sort((a, b) => a.versi.localeCompare(b.versi, 'en', { numeric: true }));
    return { sukses: true, riwayat, pesan: 'Ditemukan ' + riwayat.length + ' snapshot versi NAS.' };
  } catch (error: any) {
    return { sukses: false, riwayat: [], pesan: error?.message || String(error) };
  }
}

/** Memulihkan snapshot terpilih melalui staging; instalasi aktif dipertahankan bila penggantian gagal. */
export function pulihkanVersiRiwayatNAS(
  direktoriTerpasang: string,
  versi: string,
  opsi: { wajibDitandatangani?: boolean; kunciPublikTepercayaPEM?: string } = {},
): HasilNAS {
  const root = safePath.resolve(direktoriTerpasang);
  const induk = safePath.dirname(root);
  let stagingRoot: string | undefined;
  let cadangan: string | undefined;
  try {
    const saatIni = bacaManifest(root);
    const folder = pastikanDirektoriRiwayatAman(root, saatIni.id, false);
    if (!folder) throw new Error('Direktori riwayat NAS tidak ditemukan atau tidak aman.');
    if (typeof versi !== 'string' || !/^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?$/.test(versi)) {
      throw new Error('Versi snapshot harus menggunakan format SemVer yang valid.');
    }
    const arsip = safePath.join(folder, versi + '.nas');
    const statArsip = safeFS.lstatSync(arsip);
    if (!statArsip || !statArsip.isFile() || statArsip.isSymbolicLink()) throw new Error('Snapshot versi yang diminta tidak ditemukan.');
    if (statArsip.size > 257 * 1024 * 1024) throw new Error('Ukuran snapshot melebihi batas 257 MiB.');
    const valid = periksaPaketNAS(arsip, opsi);
    if (!valid.sukses || !valid.manifest) throw new Error('Snapshot tidak valid atau tidak tepercaya: ' + valid.pesan);
    if (valid.manifest.id !== saatIni.id || valid.manifest.target !== saatIni.target ||
        (valid.manifest.abi || '') !== (saatIni.abi || '') || valid.manifest.versi !== versi) {
      throw new Error('Identitas, target, ABI, atau versi snapshot tidak cocok dengan instalasi aktif.');
    }
    stagingRoot = safeFS.mkdtempSync(safePath.join(induk, '.nusantara-nas-restore-'));
    const staging = safePath.join(stagingRoot, 'aplikasi');
    const bytes = safeFS.readFileBufferSync(arsip);
    ArchiveBuilder.extractZip(bytes, staging, { maxEntries: 5001, maxTotalBytes: 256 * 1024 * 1024 + 1024 * 1024 });
    // Jangan sentuh instalasi aktif sampai pohon hasil ekstraksi lolos verifikasi penuh.
    verifikasiDirektoriPemulihan(staging, valid.manifest);
    cadangan = safePath.join(stagingRoot, 'versi-aktif');
    safeFS.renameSync(root, cadangan);
    try {
      safeFS.renameSync(staging, root);
    } catch (error) {
      safeFS.renameSync(cadangan, root);
      cadangan = undefined;
      throw error;
    }
    safeFS.rmSync(stagingRoot, { recursive: true, force: true });
    stagingRoot = undefined;
    return { sukses: true, jalur: root, manifest: valid.manifest, jumlahBerkas: valid.jumlahBerkas, pesan: 'Aplikasi berhasil dipulihkan ke versi ' + versi + '.' };
  } catch (error: any) {
    return { sukses: false, jalur: cadangan || root, pesan: error?.message || String(error) };
  } finally {
    if (stagingRoot && !cadangan) safeFS.rmSync(stagingRoot, { recursive: true, force: true });
  }
}
