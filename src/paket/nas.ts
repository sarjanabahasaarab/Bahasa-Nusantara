/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Format paket aplikasi native NUSANTARA (.NAS), versi kontainer 1.
 * Paket NAS adalah arsip ZIP dengan manifest berintegritas SHA-256.
 * Paket ini belum dengan sendirinya menjamin executable lintas-arsitektur.
 */
import { ArchiveBuilder } from '../build/archive-builder';
import { safeCrypto, safeFS, safeOS, safePath } from '../compiler/llvm/node-compat';
import { simpanRiwayatVersiNAS } from './nas-history';
import { jalurRelatifAman, kunciJalurPortabel } from './nas-path';

export type TargetNAS = 'pc-x86_64' | 'pc-arm64' | 'mobile-arm64' | 'lintas-platform' | 'sumber-nusantara';
export type IzinNAS = 'berkas-baca' | 'berkas-tulis' | 'jaringan' | 'kamera' | 'mikrofon' | 'lokasi' | 'notifikasi';

export interface EntriBerkasNAS {
  jalur: string;
  ukuran: number;
  sha256: string;
}

export interface ManifestNAS {
  format: 'NUSANTARA-APP';
  versiFormat: 1;
  id: string;
  nama: string;
  versi: string;
  target: TargetNAS;
  abi?: string;
  titikMasuk: string;
  izin: IzinNAS[];
  berkas: EntriBerkasNAS[];
}

export interface OpsiBuatNAS {
  direktoriSumber: string;
  berkasKeluaran?: string;
  nama: string;
  id?: string;
  versi?: string;
  target?: TargetNAS;
  abi?: string;
  titikMasuk?: string;
  izin?: IzinNAS[];
  batasBerkas?: number;
  batasTotalByte?: number;
}

export interface HasilNAS {
  sukses: boolean;
  ditandatangani?: boolean;
  penerbit?: string;
  tepercaya?: boolean;
  jalur?: string;
  manifest?: ManifestNAS;
  jumlahBerkas?: number;
  ukuranByte?: number;
  snapshotRiwayat?: string;
  pesan: string;
}

const BATAS_BERKAS_DEFAULT = 5000;
const BATAS_TOTAL_DEFAULT = 256 * 1024 * 1024;
const TARGET_VALID = new Set<TargetNAS>(['pc-x86_64','pc-arm64','mobile-arm64','lintas-platform','sumber-nusantara']);
const IZIN_VALID = new Set<IzinNAS>(['berkas-baca','berkas-tulis','jaringan','kamera','mikrofon','lokasi','notifikasi']);



function hash(bytes: Uint8Array): string {
  return ArchiveBuilder.computeSha256(bytes);
}

function validasiIdentitas(nama: string, id: string, versi: string): void {
  if (!nama.trim() || nama.length > 120) throw new Error('Nama aplikasi NAS harus berisi 1–120 karakter.');
  if (!/^[a-z0-9][a-z0-9._-]{0,119}$/i.test(id)) throw new Error('ID aplikasi NAS tidak valid.');
  if (!/^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?$/.test(versi)) {
    throw new Error('Versi aplikasi NAS harus mengikuti Semantic Versioning, contoh 1.0.0.');
  }
}

function kumpulkanBerkas(root: string, maxEntries: number, maxBytes: number): Array<{ jalur: string; bytes: Uint8Array; mode: number }> {
  const hasil: Array<{ jalur: string; bytes: Uint8Array; mode: number }> = [];
  const jalurPortabel = new Set<string>();
  let total = 0;
  const kunjungi = (direktori: string, awalan: string) => {
    for (const nama of safeFS.readdirSync(direktori).sort()) {
      if (nama === '.git' || nama === 'node_modules' || nama === '.nusantara') continue;
      const absolut = safePath.join(direktori, nama);
      const rel = awalan ? `${awalan}/${nama}` : nama;
      if (!jalurRelatifAman(rel)) throw new Error(`Jalur berkas tidak aman: ${rel}`);
      const st = safeFS.lstatSync(absolut);
      if (!st) throw new Error(`Tidak dapat memeriksa berkas: ${rel}`);
      if (st.isSymbolicLink()) throw new Error(`Tautan simbolik tidak diizinkan dalam paket NAS: ${rel}`);
      if (st.isDirectory()) {
        kunjungi(absolut, rel);
        continue;
      }
      if (!st.isFile()) throw new Error(`Jenis berkas tidak didukung dalam paket NAS: ${rel}`);
      const portableKey = kunciJalurPortabel(rel);
      if (jalurPortabel.has(portableKey)) throw new Error('Jalur berkas bertabrakan setelah normalisasi lintas platform: ' + rel);
      jalurPortabel.add(portableKey);
      const bytes = safeFS.readFileBufferSync(absolut);
      total += bytes.length;
      if (hasil.length + 1 > maxEntries) throw new Error(`Jumlah berkas melebihi batas ${maxEntries}.`);
      if (total > maxBytes) throw new Error(`Ukuran total paket melebihi batas ${maxBytes} byte.`);
      hasil.push({ jalur: rel, bytes, mode: st.mode & 0o777 });
    }
  };
  kunjungi(root, '');
  return hasil;
}

export function buatPaketNAS(opsi: OpsiBuatNAS): HasilNAS {
  try {
    const root = safePath.resolve(opsi.direktoriSumber);
    if (!safeFS.existsSync(root) || !safeFS.statSync(root)?.isDirectory()) {
      throw new Error(`Direktori sumber tidak ditemukan: ${root}`);
    }
    const id = opsi.id || opsi.nama.toLowerCase().replace(/[^a-z0-9._-]+/g, '-');
    const versi = opsi.versi || '1.0.0';
    validasiIdentitas(opsi.nama, id, versi);
    const target = opsi.target || 'lintas-platform';
    if (!TARGET_VALID.has(target)) throw new Error('Target aplikasi NAS tidak dikenal.');
    const files = kumpulkanBerkas(root, opsi.batasBerkas ?? BATAS_BERKAS_DEFAULT, opsi.batasTotalByte ?? BATAS_TOTAL_DEFAULT);
    if (files.length === 0) throw new Error('Direktori sumber tidak berisi berkas aplikasi.');
    const entry = opsi.titikMasuk || 'utama.nusantara';
    if (!jalurRelatifAman(entry) || !files.some(f => f.jalur === entry)) {
      throw new Error(`Titik masuk '${entry}' tidak ditemukan di dalam paket.`);
    }
    const manifest: ManifestNAS = {
      format: 'NUSANTARA-APP',
      versiFormat: 1,
      id,
      nama: opsi.nama,
      versi,
      target,
      abi: opsi.abi || (target === 'pc-x86_64' ? 'nusantara-elf64-v1' : target === 'pc-arm64' ? 'nusantara-aarch64-v1' : target === 'mobile-arm64' ? 'android-arm64-v1' : 'nusantara-source-v1'),
      titikMasuk: entry,
      izin: [...new Set(opsi.izin || [])],
      berkas: files.map(f => ({ jalur: f.jalur, ukuran: f.bytes.length, sha256: hash(f.bytes) })),
    };
    if (!TARGET_VALID.has(manifest.target)) throw new Error('Target aplikasi pada manifest tidak dikenal.');
    if (manifest.izin.some(i => !IZIN_VALID.has(i))) throw new Error('Manifest memuat izin aplikasi yang tidak dikenal.');
    const entries = [
      { name: 'manifest.nas.json', content: JSON.stringify(manifest, null, 2) + '\n', mode: 0o644 },
      ...files.map(f => ({ name: f.jalur, content: f.bytes, mode: f.mode || 0o644 })),
    ];
    const output = safePath.resolve(opsi.berkasKeluaran || safePath.join(root, '..', `${id}-${versi}.nas`));
    safeFS.mkdirSync(safePath.dirname(output), { recursive: true });
    safeFS.writeFileSync(output, ArchiveBuilder.createZip(entries));
    const size = safeFS.statSync(output)?.size || 0;
    return { sukses: true, jalur: output, manifest, jumlahBerkas: files.length, ukuranByte: size, pesan: `Paket NAS berhasil dibuat: ${output}` };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  }
}

export function periksaPaketNAS(berkasNAS: string, opsi: { wajibDitandatangani?: boolean; kunciPublikTepercayaPEM?: string } = {}): HasilNAS {
  const sementara = safeFS.mkdtempSync(safePath.join(safeOS.tmpdir(), 'nusantara-nas-check-'));
  try {
    const bytes = safeFS.readFileBufferSync(safePath.resolve(berkasNAS));
    if (bytes.length < 4 || bytes[0] !== 0x50 || bytes[1] !== 0x4b) throw new Error('Berkas bukan arsip paket NAS/ZIP yang valid.');
    const extracted = ArchiveBuilder.extractZip(bytes, sementara, { maxEntries: 5001, maxTotalBytes: BATAS_TOTAL_DEFAULT + 1024 * 1024 });
    const manifestPath = safePath.join(sementara, 'manifest.nas.json');
    if (!safeFS.existsSync(manifestPath)) throw new Error('Manifest manifest.nas.json tidak ditemukan.');
    const manifestText = safeFS.readFileSync(manifestPath);
    const manifest = JSON.parse(manifestText) as ManifestNAS;
    if (manifest.format !== 'NUSANTARA-APP' || manifest.versiFormat !== 1) throw new Error('Format atau versi manifest NAS tidak didukung.');
    validasiIdentitas(manifest.nama, manifest.id, manifest.versi);
    if (!Array.isArray(manifest.berkas) || !Array.isArray(manifest.izin) || manifest.berkas.length === 0) throw new Error('Struktur manifest NAS tidak valid.');
    if (!TARGET_VALID.has(manifest.target)) throw new Error('Target aplikasi pada manifest tidak dikenal.');
    const seen = new Set<string>();
    const seenPortable = new Set<string>();
    let total = 0;
    for (const item of manifest.berkas) {
      if (!jalurRelatifAman(item.jalur) || seen.has(item.jalur)) throw new Error(`Jalur manifest tidak aman atau duplikat: ${item.jalur}`);
      const portableKey = kunciJalurPortabel(item.jalur);
      if (seenPortable.has(portableKey)) throw new Error('Jalur manifest bertabrakan setelah normalisasi lintas platform: ' + item.jalur);
      seen.add(item.jalur);
      seenPortable.add(portableKey);
      const file = safePath.join(sementara, item.jalur);
      if (!safeFS.existsSync(file)) throw new Error(`Berkas paket hilang: ${item.jalur}`);
      const content = safeFS.readFileBufferSync(file);
      total += content.length;
      if (content.length !== item.ukuran || hash(content) !== item.sha256) throw new Error(`Integritas SHA-256 gagal: ${item.jalur}`);
    }
    if (!seen.has(manifest.titikMasuk)) throw new Error('Titik masuk aplikasi tidak terdaftar pada manifest.');
    const expectedEntries = new Set(['manifest.nas.json', ...seen]);
    if (safeFS.existsSync(safePath.join(sementara, 'signature.nas.json'))) expectedEntries.add('signature.nas.json');
    const actualEntries = extracted.map(file => safePath.relative(sementara, file).replace(/\\/g, '/'));
    if (actualEntries.length !== expectedEntries.size || actualEntries.some(file => !expectedEntries.has(file))) {
      throw new Error('Isi arsip tidak cocok dengan daftar berkas pada manifest NAS.');
    }
    const signaturePath = safePath.join(sementara, 'signature.nas.json');
    let ditandatangani = false;
    let penerbit: string | undefined;
    let tepercaya = false;
    if (safeFS.existsSync(signaturePath)) {
      const metadata = JSON.parse(safeFS.readFileSync(signaturePath));
      if (metadata.format !== 'NUSANTARA-NAS-SIGNATURE' || metadata.versi !== 1 || metadata.algoritma !== 'Ed25519') {
        throw new Error('Format tanda tangan NAS tidak didukung.');
      }
      if (typeof metadata.idPenerbit !== 'string' || !metadata.idPenerbit.trim() || metadata.idPenerbit.length > 160) {
        throw new Error('Identitas penerbit pada tanda tangan tidak valid.');
      }
      if (typeof metadata.kunciPublikPEM !== 'string' || !metadata.kunciPublikPEM.includes('PUBLIC KEY') ||
          typeof metadata.tandaTangan !== 'string' || !metadata.tandaTangan.trim() ||
          typeof metadata.sidikJariKunci !== 'string' || !/^[a-f0-9]{64}$/i.test(metadata.sidikJariKunci)) {
        throw new Error('Metadata kunci atau tanda tangan NAS tidak valid.');
      }
      if (typeof metadata.ditandatanganiPada !== 'string') {
        throw new Error('Waktu penandatanganan NAS tidak valid.');
      }
      const waktuTandaTangan = Date.parse(metadata.ditandatanganiPada);
      if (!Number.isFinite(waktuTandaTangan) || new Date(waktuTandaTangan).toISOString() !== metadata.ditandatanganiPada) {
        throw new Error('Waktu penandatanganan NAS harus berupa timestamp ISO 8601 UTC yang valid.');
      }
      const fingerprint = ArchiveBuilder.computeSha256(new TextEncoder().encode(metadata.kunciPublikPEM));
      if (fingerprint !== metadata.sidikJariKunci.toLowerCase()) throw new Error('Sidik jari kunci penerbit tidak cocok.');
      if (opsi.kunciPublikTepercayaPEM && opsi.kunciPublikTepercayaPEM !== metadata.kunciPublikPEM) {
        throw new Error('Kunci penerbit tidak cocok dengan kunci publik tepercaya.');
      }
      const validSignature = safeCrypto.verifyEd25519(new TextEncoder().encode(manifestText), metadata.tandaTangan, metadata.kunciPublikPEM);
      if (!validSignature) throw new Error('Tanda tangan Ed25519 paket NAS tidak valid.');
      ditandatangani = true;
      penerbit = metadata.idPenerbit;
      tepercaya = Boolean(opsi.kunciPublikTepercayaPEM);
    } else if (opsi.wajibDitandatangani || opsi.kunciPublikTepercayaPEM) {
      throw new Error('Paket NAS tidak memiliki tanda tangan penerbit.');
    }
    if (manifest.izin.some(i => !IZIN_VALID.has(i))) throw new Error('Manifest memuat izin aplikasi yang tidak dikenal.');
    return {
      sukses: true, manifest, jumlahBerkas: manifest.berkas.length, ukuranByte: total,
      ditandatangani, penerbit, tepercaya,
      pesan: `Paket NAS valid: ${manifest.nama} ${manifest.versi} (${manifest.berkas.length} berkas).${ditandatangani ? ` Tanda tangan Ed25519 valid dari ${penerbit}.` : ' Paket belum ditandatangani.'}`,
    };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  } finally {
    safeFS.rmSync(sementara, { recursive: true, force: true });
  }
}

export function pasangPaketNAS(
  berkasNAS: string,
  direktoriTujuan: string,
  opsi: { wajibDitandatangani?: boolean; kunciPublikTepercayaPEM?: string } = {},
): HasilNAS {
  const tujuan = safePath.resolve(direktoriTujuan);
  let sementara: string | undefined;
  try {
    const induk = safePath.dirname(tujuan);
    if (!safeFS.existsSync(induk)) safeFS.mkdirSync(induk, { recursive: true });
    const statusInduk = safeFS.lstatSync(induk);
    if (!statusInduk?.isDirectory() || statusInduk.isSymbolicLink()) {
      throw new Error('Direktori induk pemasangan NAS harus berupa direktori biasa, bukan symlink.');
    }
    if (lstatOpsionalNAS(tujuan)) {
      throw new Error(`Lokasi pemasangan sudah ada: ${tujuan}`);
    }
    sementara = safeFS.mkdtempSync(safePath.join(induk, '.nusantara-nas-install-'));
    // Snapshot satu arsip dipakai untuk verifikasi dan ekstraksi agar kebijakan
    // tanda tangan tidak dapat dilewati melalui pergantian berkas (TOCTOU).
    const snapshot = safePath.join(sementara, 'paket.nas');
    const bytes = safeFS.readFileBufferSync(safePath.resolve(berkasNAS));
    safeFS.writeFileSync(snapshot, bytes);
    const valid = periksaPaketNAS(snapshot, opsi);
    if (!valid.sukses || !valid.manifest) throw new Error(valid.pesan);
    const staging = safePath.join(sementara, 'aplikasi');
    ArchiveBuilder.extractZip(bytes, staging, { maxEntries: 5001, maxTotalBytes: BATAS_TOTAL_DEFAULT + 1024 * 1024 });
    // Pastikan direktori induk masih objek direktori biasa sebelum commit.
    const indukTerakhir = safeFS.lstatSync(induk);
    if (!indukTerakhir?.isDirectory() || indukTerakhir.isSymbolicLink() || lstatOpsionalNAS(tujuan)) {
      throw new Error('Lokasi pemasangan berubah selama proses; pemasangan dibatalkan.');
    }
    safeFS.renameSync(staging, tujuan);
    return { sukses: true, jalur: tujuan, manifest: valid.manifest, jumlahBerkas: valid.jumlahBerkas, pesan: `Aplikasi ${valid.manifest.nama} berhasil dipasang di ${tujuan}. Jalankan hanya setelah meninjau izin dan sumber aplikasi.` };
  } catch (error: any) {
    return { sukses: false, jalur: tujuan, pesan: error?.message || String(error) };
  } finally {
    if (sementara) safeFS.rmSync(sementara, { recursive: true, force: true });
  }
}

/** Membandingkan versi SemVer tanpa mengubah atau mengandalkan locale host. */
function bandingkanVersiNAS(kiri: string, kanan: string): number {
  const parse = (versi: string) => {
    const cocok = /^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-([0-9A-Za-z.-]+))?(?:\+[0-9A-Za-z.-]+)?$/.exec(versi);
    if (!cocok) throw new Error('Versi aplikasi NAS tidak mengikuti Semantic Versioning.');
    const pra = cocok[4] ? cocok[4].split('.') : [];
    if (pra.some((bagian) => !bagian || (/^\d+$/.test(bagian) && bagian.length > 1 && bagian.startsWith('0')))) {
      throw new Error('Identitas versi prarilis NAS tidak valid menurut Semantic Versioning.');
    }
    return {
      inti: [BigInt(cocok[1]), BigInt(cocok[2]), BigInt(cocok[3])],
      pra,
    };
  };
  const a = parse(kiri);
  const b = parse(kanan);
  for (let i = 0; i < 3; i++) {
    if (a.inti[i] !== b.inti[i]) return a.inti[i] < b.inti[i] ? -1 : 1;
  }
  if (a.pra.length === 0 || b.pra.length === 0) {
    if (a.pra.length === b.pra.length) return 0;
    return a.pra.length === 0 ? 1 : -1;
  }
  const panjang = Math.max(a.pra.length, b.pra.length);
  for (let i = 0; i < panjang; i++) {
    if (a.pra[i] === undefined || b.pra[i] === undefined) {
      if (a.pra[i] === b.pra[i]) return 0;
      return a.pra[i] === undefined ? -1 : 1;
    }
    if (a.pra[i] === b.pra[i]) continue;
    const an = /^\d+$/.test(a.pra[i]);
    const bn = /^\d+$/.test(b.pra[i]);
    if (an && bn) return BigInt(a.pra[i]) < BigInt(b.pra[i]) ? -1 : 1;
    if (an !== bn) return an ? -1 : 1;
    return a.pra[i] < b.pra[i] ? -1 : 1;
  }
  return 0;
}

type StatusJurnalNAS = 'siap' | 'versi-lama-dipindah' | 'versi-baru-terpasang';
interface JurnalPembaruanNAS {
  format: 'NUSANTARA-NAS-UPDATE';
  versi: 1;
  tujuan: string;
  direktoriSementara: string;
  status: StatusJurnalNAS;
}

function jalurJurnalNAS(tujuan: string): string {
  const sidik = hash(new TextEncoder().encode(tujuan)).slice(0, 24);
  return safePath.join(safePath.dirname(tujuan), `.nusantara-nas-update-${sidik}.json`);
}

function lstatOpsionalNAS(jalur: string): ReturnType<typeof safeFS.lstatSync> | undefined {
  try {
    return safeFS.lstatSync(jalur);
  } catch (error: any) {
    if (error?.code === 'ENOENT') return undefined;
    throw error;
  }
}

/** Menolak symlink pada setiap komponen jalur induk, bukan hanya komponen terakhir. */
function validasiRantaiDirektoriNAS(jalur: string): void {
  let saatIni = safePath.resolve(jalur);
  const rantai: string[] = [];
  while (true) {
    rantai.push(saatIni);
    const induk = safePath.dirname(saatIni);
    if (induk === saatIni) break;
    saatIni = induk;
  }
  for (let i = rantai.length - 1; i >= 0; i--) {
    const status = lstatOpsionalNAS(rantai[i]);
    // Komponen yang belum ada tidak dapat memiliki turunan yang ada.
    if (!status) return;
    if (!status.isDirectory() || status.isSymbolicLink()) {
      throw new Error('Rantai direktori NAS mengandung symlink atau objek non-direktori: ' + rantai[i]);
    }
  }
}

function simpanJurnalNAS(jalur: string, jurnal: JurnalPembaruanNAS): void {
  // Nama tetap '.tmp' dapat dipersiapkan sebagai symlink ke berkas di luar transaksi.
  // mkdtemp membuat direktori unik secara eksklusif pada filesystem induk.
  const direktoriSementara = safeFS.mkdtempSync(jalur + '.tmp-');
  const berkasSementara = safePath.join(direktoriSementara, 'jurnal.json');
  try {
    safeFS.writeFileSync(berkasSementara, JSON.stringify(jurnal) + '\n');
    safeFS.renameSync(berkasSementara, jalur);
  } finally {
    safeFS.rmSync(direktoriSementara, { recursive: true, force: true });
  }
}

/** Memulihkan atau membersihkan transaksi NAS yang tertinggal setelah proses/mesin terhenti. */
export function pulihkanPembaruanNAS(direktoriTerpasang: string): HasilNAS {
  const tujuan = safePath.resolve(direktoriTerpasang);
  const induk = safePath.dirname(tujuan);
  const jalurJurnal = jalurJurnalNAS(tujuan);
  try {
    // Periksa seluruh rantai komponen sebelum menyentuh jurnal/artefak.
    // lstat pada komponen terakhir saja tidak mendeteksi symlink leluhur
    // ketika komponen anak di bawah symlink tersebut belum ada.
    validasiRantaiDirektoriNAS(induk);
    const statusInduk = lstatOpsionalNAS(induk);
    if (!statusInduk) return { sukses: true, jalur: tujuan, pesan: 'Tidak ada jurnal pembaruan NAS yang perlu dipulihkan.' };
    const statusJurnal = lstatOpsionalNAS(jalurJurnal);
    if (!statusJurnal) return { sukses: true, jalur: tujuan, pesan: 'Tidak ada jurnal pembaruan NAS yang perlu dipulihkan.' };
    if (!statusJurnal.isFile() || statusJurnal.isSymbolicLink()) throw new Error('Jurnal pembaruan NAS bukan berkas biasa; pemulihan dihentikan.');
    const jurnal = JSON.parse(safeFS.readFileSync(jalurJurnal)) as JurnalPembaruanNAS;
    if (jurnal.format !== 'NUSANTARA-NAS-UPDATE' || jurnal.versi !== 1 ||
        jurnal.tujuan !== safePath.basename(tujuan) ||
        typeof jurnal.direktoriSementara !== 'string' ||
        safePath.basename(jurnal.direktoriSementara) !== jurnal.direktoriSementara ||
        !jurnal.direktoriSementara.startsWith('.nusantara-nas-upgrade-') ||
        !['siap', 'versi-lama-dipindah', 'versi-baru-terpasang'].includes(jurnal.status)) {
      throw new Error('Isi jurnal pembaruan NAS tidak valid; data dipertahankan untuk pemeriksaan manual.');
    }
    const sementara = safePath.join(induk, jurnal.direktoriSementara);
    const statusSementara = lstatOpsionalNAS(sementara);
    // Jangan pernah mengikuti direktori staging berupa symlink: jalur cadangan
    // di bawahnya dapat menunjuk ke direktori di luar area transaksi.
    if (statusSementara && (!statusSementara.isDirectory() || statusSementara.isSymbolicLink())) {
      throw new Error('Direktori staging pembaruan NAS bukan direktori biasa; pemulihan dihentikan.');
    }
    if (!statusSementara && jurnal.status !== 'versi-baru-terpasang') {
      throw new Error('Direktori staging pembaruan NAS hilang; bukti transaksi dipertahankan untuk pemeriksaan manual.');
    }
    const cadangan = safePath.join(sementara, 'versi-sebelumnya');
    const statusCadangan = statusSementara ? lstatOpsionalNAS(cadangan) : undefined;
    const statusTujuan = lstatOpsionalNAS(tujuan);
    if (jurnal.status === 'versi-baru-terpasang' && statusTujuan?.isDirectory() && !statusTujuan.isSymbolicLink()) {
      // Status jurnal saja tidak cukup untuk menghapus cadangan versi lama.
      const manifestTujuan = safePath.join(tujuan, 'manifest.nas.json');
      const statusManifestTujuan = lstatOpsionalNAS(manifestTujuan);
      if (!statusManifestTujuan || !statusManifestTujuan.isFile() || statusManifestTujuan.isSymbolicLink()) {
        throw new Error('Manifest instalasi baru tidak valid; cadangan versi lama dipertahankan.');
      }
      try {
        const manifestBaru = JSON.parse(safeFS.readFileSync(manifestTujuan));
        if (manifestBaru.format !== 'NUSANTARA-APP' || manifestBaru.versiFormat !== 1 ||
            typeof manifestBaru.nama !== 'string' || typeof manifestBaru.id !== 'string' ||
            typeof manifestBaru.versi !== 'string' || !TARGET_VALID.has(manifestBaru.target) ||
            !Array.isArray(manifestBaru.izin) || manifestBaru.izin.some((izin: unknown) => typeof izin !== 'string' || !IZIN_VALID.has(izin as IzinNAS)) ||
            !Array.isArray(manifestBaru.berkas) || manifestBaru.berkas.length === 0 ||
            typeof manifestBaru.titikMasuk !== 'string' || !jalurRelatifAman(manifestBaru.titikMasuk)) {
          throw new Error('Struktur manifest instalasi baru tidak dikenali.');
        }
        validasiIdentitas(manifestBaru.nama, manifestBaru.id, manifestBaru.versi);

        // Sebelum cadangan versi lama dihapus, cocokkan seluruh pohon instalasi
        // dengan manifest: jalur, tipe objek, ukuran, dan hash setiap payload.
        const berkasDiharapkan = new Map<string, EntriBerkasNAS>();
        const direktoriDiharapkan = new Set<string>();
        const jalurPortabel = new Set<string>();
        for (const entri of manifestBaru.berkas) {
          if (!entri || typeof entri.jalur !== 'string' || !jalurRelatifAman(entri.jalur) ||
              !Number.isSafeInteger(entri.ukuran) || entri.ukuran < 0 ||
              typeof entri.sha256 !== 'string' || !/^[a-f0-9]{64}$/i.test(entri.sha256) ||
              berkasDiharapkan.has(entri.jalur)) {
            throw new Error('Daftar berkas pada manifest instalasi baru tidak valid.');
          }
          const kunciPortabel = kunciJalurPortabel(entri.jalur);
          if (jalurPortabel.has(kunciPortabel)) {
            throw new Error('Jalur manifest instalasi baru bertabrakan setelah normalisasi lintas platform.');
          }
          jalurPortabel.add(kunciPortabel);
          berkasDiharapkan.set(entri.jalur, entri);
          const bagian = entri.jalur.split('/');
          for (let i = 1; i < bagian.length; i++) {
            direktoriDiharapkan.add(bagian.slice(0, i).join('/'));
          }
        }
        if (!berkasDiharapkan.has(manifestBaru.titikMasuk)) {
          throw new Error('Titik masuk instalasi baru tidak tercatat pada manifest.');
        }
        const berkasDitemukan = new Set<string>();
        const direktoriDitemukan = new Set<string>();
        const periksaPohon = (direktori: string, awalan: string): void => {
          for (const nama of safeFS.readdirSync(direktori).sort()) {
            const relatif = awalan ? awalan + '/' + nama : nama;
            const absolut = safePath.join(direktori, nama);
            const status = safeFS.lstatSync(absolut);
            if (!status || status.isSymbolicLink()) {
              throw new Error('Instalasi baru berisi symlink atau objek yang tidak dapat diperiksa: ' + relatif);
            }
            if (status.isDirectory()) {
              if (!direktoriDiharapkan.has(relatif)) {
                throw new Error('Direktori tambahan tidak tercatat pada manifest instalasi baru: ' + relatif);
              }
              direktoriDitemukan.add(relatif);
              periksaPohon(absolut, relatif);
              continue;
            }
            if (!status.isFile()) {
              throw new Error('Jenis objek instalasi baru tidak didukung: ' + relatif);
            }
            if (relatif === 'manifest.nas.json') {
              berkasDitemukan.add(relatif);
              continue;
            }
            const entri = berkasDiharapkan.get(relatif);
            if (!entri) throw new Error('Berkas tambahan tidak tercatat pada manifest instalasi baru: ' + relatif);
            const isi = safeFS.readFileBufferSync(absolut);
            if (isi.length !== entri.ukuran || hash(isi) !== entri.sha256) {
              throw new Error('Integritas payload instalasi baru gagal: ' + relatif);
            }
            berkasDitemukan.add(relatif);
          }
        };
        periksaPohon(tujuan, '');
        if (berkasDitemukan.size !== berkasDiharapkan.size + 1 ||
            direktoriDitemukan.size !== direktoriDiharapkan.size ||
            [...berkasDiharapkan.keys()].some((jalur) => !berkasDitemukan.has(jalur))) {
          throw new Error('Isi instalasi baru tidak cocok dengan manifest.');
        }
      } catch (error: any) {
        throw new Error('Instalasi baru tidak dapat diverifikasi; cadangan dipertahankan. ' + (error?.message || String(error)));
      }
      safeFS.rmSync(sementara, { recursive: true, force: true });
      safeFS.rmSync(jalurJurnal, { force: true });
      safeFS.rmSync(jalurJurnal + '.tmp', { force: true });
      return { sukses: true, jalur: tujuan, pesan: 'Pembaruan NAS sebelumnya telah selesai; sisa jurnal dan cadangan dibersihkan.' };
    }
    if (statusCadangan?.isDirectory() && !statusCadangan.isSymbolicLink()) {
      if (statusTujuan) safeFS.rmSync(tujuan, { recursive: true, force: true });
      safeFS.renameSync(cadangan, tujuan);
      safeFS.rmSync(sementara, { recursive: true, force: true });
      safeFS.rmSync(jalurJurnal, { force: true });
      safeFS.rmSync(jalurJurnal + '.tmp', { force: true });
      return { sukses: true, jalur: tujuan, pesan: 'Instalasi NAS versi sebelumnya berhasil dipulihkan dari jurnal.' };
    }
    if (jurnal.status === 'siap' && statusTujuan?.isDirectory() && !statusTujuan.isSymbolicLink()) {
      safeFS.rmSync(sementara, { recursive: true, force: true });
      safeFS.rmSync(jalurJurnal, { force: true });
      safeFS.rmSync(jalurJurnal + '.tmp', { force: true });
      return { sukses: true, jalur: tujuan, pesan: 'Pembaruan NAS belum memindahkan instalasi lama; jurnal yang belum digunakan dibersihkan.' };
    }
    throw new Error('Jurnal NAS menunjukkan instalasi/cadangan tidak lengkap. Tidak ada berkas yang dihapus; perlu pemulihan manual.');
  } catch (error: any) {
    return { sukses: false, jalur: tujuan, pesan: error?.message || String(error) };
  }
}

/**
 * Memperbarui instalasi NAS dengan staging dan penggantian direktori atomik.
 * Jika rename versi baru gagal, direktori versi lama dipulihkan.
 */
export function perbaruiPaketNAS(
  berkasNAS: string,
  direktoriTerpasang: string,
  opsi: { wajibDitandatangani?: boolean; kunciPublikTepercayaPEM?: string } = {},
): HasilNAS {
  const tujuan = safePath.resolve(direktoriTerpasang);
  const induk = safePath.dirname(tujuan);
  let sementara: string | undefined;
  let cadangan: string | undefined;
  let cadanganHarusDipertahankan = false;
  let versiLama: ManifestNAS | undefined;
  let jurnalDitulis = false;

  try {
    const pemulihan = pulihkanPembaruanNAS(tujuan);
    if (!pemulihan.sukses) throw new Error('Pemulihan pembaruan sebelumnya gagal: ' + pemulihan.pesan);
    const statusTujuan = safeFS.lstatSync(tujuan);
    if (!statusTujuan || !statusTujuan.isDirectory() || statusTujuan.isSymbolicLink()) {
      throw new Error('Lokasi aplikasi lama tidak ditemukan atau bukan direktori instalasi biasa.');
    }
    const manifestLamaPath = safePath.join(tujuan, 'manifest.nas.json');
    if (!safeFS.existsSync(manifestLamaPath)) throw new Error('Manifest instalasi lama tidak ditemukan; pembaruan dibatalkan.');
    versiLama = JSON.parse(safeFS.readFileSync(manifestLamaPath)) as ManifestNAS;
    if (versiLama.format !== 'NUSANTARA-APP' || versiLama.versiFormat !== 1) {
      throw new Error('Instalasi lama bukan paket NAS yang dikenali.');
    }
    validasiIdentitas(versiLama.nama, versiLama.id, versiLama.versi);

    // Snapshot tunggal memastikan paket yang diverifikasi sama dengan yang diekstrak.
    sementara = safeFS.mkdtempSync(safePath.join(induk, '.nusantara-nas-upgrade-'));
    const snapshot = safePath.join(sementara, 'paket.nas');
    const bytes = safeFS.readFileBufferSync(safePath.resolve(berkasNAS));
    safeFS.writeFileSync(snapshot, bytes);
    const valid = periksaPaketNAS(snapshot, opsi);
    if (!valid.sukses || !valid.manifest) throw new Error(valid.pesan);
    if (valid.manifest.id !== versiLama.id) {
      throw new Error('ID paket baru tidak cocok dengan aplikasi yang terpasang; pembaruan dibatalkan.');
    }
    if (valid.manifest.target !== versiLama.target || (valid.manifest.abi || '') !== (versiLama.abi || '')) {
      throw new Error('Target atau ABI paket baru tidak cocok dengan instalasi lama; pembaruan dibatalkan.');
    }
    const perbandingan = bandingkanVersiNAS(valid.manifest.versi, versiLama.versi);
    if (perbandingan <= 0) {
      throw new Error(perbandingan === 0
        ? 'Versi paket sama dengan versi terpasang; tidak ada pembaruan.'
        : 'Penurunan versi (downgrade) ditolak.');
    }

    const staging = safePath.join(sementara, 'aplikasi-baru');
    ArchiveBuilder.extractZip(bytes, staging, {
      maxEntries: 5001,
      maxTotalBytes: BATAS_TOTAL_DEFAULT + 1024 * 1024,
    });
    // Snapshot dibuat setelah validasi dan staging, tepat sebelum direktori lama dipindahkan.
    const snapshotVersiLama = simpanRiwayatVersiNAS(tujuan, { gunakanJikaSudahAda: true });
    if (!snapshotVersiLama.sukses || !snapshotVersiLama.jalur) {
      throw new Error('Pembaruan dibatalkan karena snapshot versi lama gagal dibuat: ' + snapshotVersiLama.pesan);
    }

    cadangan = safePath.join(sementara, 'versi-sebelumnya');
    const jalurJurnal = jalurJurnalNAS(tujuan);
    const namaSementara = safePath.basename(sementara);
    simpanJurnalNAS(jalurJurnal, { format: 'NUSANTARA-NAS-UPDATE', versi: 1, tujuan: safePath.basename(tujuan), direktoriSementara: namaSementara, status: 'siap' });
    jurnalDitulis = true;

    // Kedua direktori berada pada filesystem yang sama; rename direktori bersifat atomik.
    safeFS.renameSync(tujuan, cadangan);
    try {
      simpanJurnalNAS(jalurJurnal, { format: 'NUSANTARA-NAS-UPDATE', versi: 1, tujuan: safePath.basename(tujuan), direktoriSementara: namaSementara, status: 'versi-lama-dipindah' });
      safeFS.renameSync(staging, tujuan);
      simpanJurnalNAS(jalurJurnal, { format: 'NUSANTARA-NAS-UPDATE', versi: 1, tujuan: safePath.basename(tujuan), direktoriSementara: namaSementara, status: 'versi-baru-terpasang' });
    } catch (kesalahanPemasangan) {
      try {
        safeFS.renameSync(cadangan, tujuan);
        safeFS.rmSync(jalurJurnal, { force: true });
        jurnalDitulis = false;
        cadangan = undefined;
      } catch (kesalahanPemulihan) {
        cadanganHarusDipertahankan = true;
        throw new Error(
          'Pemasangan versi baru gagal dan pemulihan otomatis juga gagal. ' +
          'Versi lama dipertahankan di ' + cadangan + '. ' +
          'Kesalahan pemasangan: ' + (kesalahanPemasangan as any)?.message +
          '; kesalahan pemulihan: ' + (kesalahanPemulihan as any)?.message,
        );
      }
      throw kesalahanPemasangan;
    }

    return {
      sukses: true,
      jalur: tujuan,
      manifest: valid.manifest,
      jumlahBerkas: valid.jumlahBerkas,
      snapshotRiwayat: snapshotVersiLama.jalur,
      pesan: `Aplikasi NAS ${valid.manifest.nama} berhasil diperbarui dari ${versiLama.versi} ke ${valid.manifest.versi}. Snapshot versi lama tersimpan di ${snapshotVersiLama.jalur}.`,
    };
  } catch (error: any) {
    return { sukses: false, jalur: cadanganHarusDipertahankan ? cadangan : tujuan, manifest: versiLama, pesan: error?.message || String(error) };
  } finally {
    if (sementara && !cadanganHarusDipertahankan) {
      safeFS.rmSync(sementara, { recursive: true, force: true });
      if (jurnalDitulis) {
        safeFS.rmSync(jalurJurnalNAS(tujuan), { force: true });
        safeFS.rmSync(jalurJurnalNAS(tujuan) + '.tmp', { force: true });
      }
    }
  }
}

/** Menghapus hanya direktori yang memiliki manifest aplikasi NAS yang valid. */
export function hapusPaketNAS(direktori: string, idDiharapkan?: string): HasilNAS {
  const root = safePath.resolve(direktori);
  const manifestPath = safePath.join(root, 'manifest.nas.json');
  try {
    // Jangan mengikuti tautan simbolik pada direktori instalasi maupun manifest.
    // lstat (bukan stat/exists) memeriksa objek jalur itu sendiri.
    const statusRoot = safeFS.lstatSync(root);
    if (!statusRoot || !statusRoot.isDirectory() || statusRoot.isSymbolicLink()) {
      throw new Error('Lokasi instalasi NAS bukan direktori biasa; penghapusan dibatalkan.');
    }
    const statusManifest = safeFS.lstatSync(manifestPath);
    if (!statusManifest || !statusManifest.isFile() || statusManifest.isSymbolicLink()) {
      throw new Error('Manifest NAS bukan berkas biasa; direktori tidak akan dihapus.');
    }
    const manifest = JSON.parse(safeFS.readFileSync(manifestPath)) as ManifestNAS;
    if (manifest.format !== 'NUSANTARA-APP' || manifest.versiFormat !== 1) throw new Error('Direktori bukan instalasi NAS yang dikenali.');
    validasiIdentitas(manifest.nama, manifest.id, manifest.versi);
    if (idDiharapkan && manifest.id !== idDiharapkan) throw new Error('ID aplikasi tidak cocok; penghapusan dibatalkan.');
    // Manifest yang hanya meniru identitas tidak cukup untuk mengizinkan
    // penghapusan rekursif direktori. Pastikan struktur paket NAS masuk akal.
    if (!TARGET_VALID.has(manifest.target) ||
        !Array.isArray(manifest.izin) ||
        manifest.izin.some((izin) => !IZIN_VALID.has(izin)) ||
        !Array.isArray(manifest.berkas) || manifest.berkas.length === 0 ||
        typeof manifest.titikMasuk !== 'string' ||
        !jalurRelatifAman(manifest.titikMasuk)) {
      throw new Error('Struktur manifest NAS tidak valid; penghapusan dibatalkan.');
    }
    const jalurManifest = new Set<string>();
    for (const entri of manifest.berkas) {
      if (!entri || typeof entri.jalur !== 'string' ||
          !jalurRelatifAman(entri.jalur) || jalurManifest.has(entri.jalur) ||
          !Number.isSafeInteger(entri.ukuran) || entri.ukuran < 0 ||
          typeof entri.sha256 !== 'string' || !/^[a-f0-9]{64}$/i.test(entri.sha256)) {
        throw new Error('Daftar berkas pada manifest NAS tidak valid; penghapusan dibatalkan.');
      }
      jalurManifest.add(entri.jalur);
    }
    if (!jalurManifest.has(manifest.titikMasuk)) {
      throw new Error('Titik masuk tidak terdaftar pada manifest NAS; penghapusan dibatalkan.');
    }

    // Verifikasi seluruh pohon instalasi sebelum penghapusan rekursif.
    // Berkas tambahan, symlink, atau payload yang berubah dapat berisi data
    // pengguna maupun objek di luar paket; dalam kondisi itu jangan menghapus.
    const berkasDiharapkan = new Map<string, EntriBerkasNAS>();
    const direktoriDiharapkan = new Set<string>();
    for (const entri of manifest.berkas) {
      berkasDiharapkan.set(entri.jalur, entri);
      const bagian = entri.jalur.split('/');
      for (let i = 1; i < bagian.length; i++) {
        direktoriDiharapkan.add(bagian.slice(0, i).join('/'));
      }
    }
    const berkasDitemukan = new Set<string>();
    const metadataDitemukan = new Set<string>();
    const direktoriDitemukan = new Set<string>();
    const periksaPohon = (direktori: string, awalan: string): void => {
      for (const nama of safeFS.readdirSync(direktori).sort()) {
        const relatif = awalan ? awalan + '/' + nama : nama;
        const absolut = safePath.join(direktori, nama);
        const status = safeFS.lstatSync(absolut);
        if (!status || status.isSymbolicLink()) {
          throw new Error('Instalasi NAS berisi symlink atau objek yang tidak dapat diperiksa: ' + relatif);
        }
        if (status.isDirectory()) {
          if (!direktoriDiharapkan.has(relatif)) {
            throw new Error('Direktori tambahan tidak tercatat pada manifest; penghapusan dibatalkan: ' + relatif);
          }
          direktoriDitemukan.add(relatif);
          periksaPohon(absolut, relatif);
          continue;
        }
        if (!status.isFile()) {
          throw new Error('Jenis objek instalasi tidak didukung; penghapusan dibatalkan: ' + relatif);
        }
        // Manifest dan metadata tanda tangan adalah metadata paket yang
        // memang diekstrak saat instalasi, tetapi bukan payload aplikasi
        // yang dicantumkan di manifest.berkas.
        if (relatif === 'manifest.nas.json' || relatif === 'signature.nas.json') {
          metadataDitemukan.add(relatif);
          continue;
        }
        const entri = berkasDiharapkan.get(relatif);
        if (!entri) {
          throw new Error('Berkas tambahan tidak tercatat pada manifest; penghapusan dibatalkan: ' + relatif);
        }
        const isi = safeFS.readFileBufferSync(absolut);
        if (isi.length !== entri.ukuran || hash(isi) !== entri.sha256) {
          throw new Error('Integritas berkas instalasi berubah; penghapusan dibatalkan: ' + relatif);
        }
        berkasDitemukan.add(relatif);
      }
    };
    periksaPohon(root, '');
    if (berkasDitemukan.size !== berkasDiharapkan.size ||
        !metadataDitemukan.has('manifest.nas.json') ||
        metadataDitemukan.size !== 1 + (metadataDitemukan.has('signature.nas.json') ? 1 : 0) ||
        direktoriDitemukan.size !== direktoriDiharapkan.size ||
        [...berkasDiharapkan.keys()].some((jalur) => !berkasDitemukan.has(jalur))) {
      throw new Error('Isi direktori instalasi tidak cocok dengan manifest; data dipertahankan.');
    }

    // Deteksi pergantian objek selama pembacaan manifest sebelum operasi hapus.
    const rootTerakhir = safeFS.lstatSync(root);
    const manifestTerakhir = safeFS.lstatSync(manifestPath);
    if (!rootTerakhir?.isDirectory() || rootTerakhir.isSymbolicLink() ||
        rootTerakhir.mode !== statusRoot.mode ||
        !manifestTerakhir?.isFile() || manifestTerakhir.isSymbolicLink() ||
        manifestTerakhir.mode !== statusManifest.mode || manifestTerakhir.size !== statusManifest.size) {
      throw new Error('Lokasi instalasi berubah saat pemeriksaan; penghapusan dibatalkan.');
    }
    safeFS.rmSync(root, { recursive: true, force: false });
    return { sukses: true, manifest, jalur: root, pesan: `Aplikasi NAS ${manifest.nama} berhasil dihapus dari ${root}.` };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  }
}
