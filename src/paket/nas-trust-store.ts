/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Penyimpanan lokal penerbit tepercaya untuk paket NUSANTARA (.NAS).
 * Kepercayaan hanya ditambahkan melalui tindakan eksplisit pemanggil.
 */
import { ArchiveBuilder } from '../build/archive-builder';
import { safeFS, safePath } from '../compiler/llvm/node-compat';
import {
  PernyataanRotasiKunciNAS,
  verifikasiPernyataanRotasiKunciNAS,
} from './nas-signature';

export type StatusKunciPenerbitNAS = 'tepercaya' | 'dicabut' | 'dirotasi';

export interface KunciTerdaftarNAS {
  sidikJari: string;
  kunciPublikPEM: string;
  status: StatusKunciPenerbitNAS;
  ditambahkanPada: string;
  dicabutPada?: string;
  alasanPencabutan?: string;
  digantiDengan?: string;
}

export interface PenerbitTerdaftarNAS {
  id: string;
  kunci: KunciTerdaftarNAS[];
}

export interface TrustStoreNAS {
  format: 'NUSANTARA-NAS-TRUST-STORE';
  versi: 1;
  penerbit: PenerbitTerdaftarNAS[];
}

const FORMAT = 'NUSANTARA-NAS-TRUST-STORE';
const BATAS_BYTE = 4 * 1024 * 1024;

function sidikJari(kunciPublikPEM: string): string {
  return ArchiveBuilder.computeSha256(new TextEncoder().encode(kunciPublikPEM));
}

function waktuUTC(): string {
  return new Date().toISOString();
}

function idValid(id: unknown): id is string {
  return typeof id === 'string' && id.trim().length > 0 && id.length <= 160;
}

function storeKosong(): TrustStoreNAS {
  return { format: FORMAT, versi: 1, penerbit: [] };
}

function validasiStore(value: unknown): TrustStoreNAS {
  if (!value || typeof value !== 'object') throw new Error('Trust store NAS bukan objek JSON.');
  const store = value as Partial<TrustStoreNAS>;
  if (store.format !== FORMAT || store.versi !== 1 || !Array.isArray(store.penerbit)) {
    throw new Error('Format atau versi trust store NAS tidak didukung.');
  }
  const ids = new Set<string>();
  const fingerprints = new Set<string>();
  const keysByFingerprint = new Map<string, KunciTerdaftarNAS>();
  for (const penerbit of store.penerbit) {
    if (!penerbit || !idValid(penerbit.id) || !Array.isArray(penerbit.kunci) || ids.has(penerbit.id)) {
      throw new Error('Entri penerbit trust store NAS tidak valid atau duplikat.');
    }
    ids.add(penerbit.id);
    for (const key of penerbit.kunci) {
      if (!key || typeof key !== 'object' ||
          typeof key.kunciPublikPEM !== 'string' || !key.kunciPublikPEM.includes('PUBLIC KEY') ||
          typeof key.sidikJari !== 'string' || !/^[a-f0-9]{64}$/.test(key.sidikJari) ||
          sidikJari(key.kunciPublikPEM) !== key.sidikJari ||
          !['tepercaya', 'dicabut', 'dirotasi'].includes(key.status) ||
          typeof key.ditambahkanPada !== 'string' ||
          !Number.isFinite(Date.parse(key.ditambahkanPada)) ||
          new Date(Date.parse(key.ditambahkanPada)).toISOString() !== key.ditambahkanPada ||
          fingerprints.has(key.sidikJari)) {
        throw new Error('Entri kunci trust store NAS tidak valid atau fingerprint duplikat.');
      }
      if (key.status === 'dicabut' &&
          (typeof key.dicabutPada !== 'string' || !Number.isFinite(Date.parse(key.dicabutPada)) ||
           new Date(Date.parse(key.dicabutPada)).toISOString() !== key.dicabutPada)) {
        throw new Error('Metadata pencabutan kunci NAS tidak valid.');
      }
      if (key.status === 'dirotasi' &&
          (typeof key.digantiDengan !== 'string' || !/^[a-f0-9]{64}$/.test(key.digantiDengan))) {
        throw new Error('Metadata rotasi kunci NAS tidak valid.');
      }
      fingerprints.add(key.sidikJari);
      keysByFingerprint.set(key.sidikJari, key);
    }
  }
  for (const publisher of store.penerbit) {
    for (const key of publisher.kunci) {
      if (key.status === 'dirotasi') {
        const replacement = keysByFingerprint.get(key.digantiDengan!);
        if (!replacement || replacement.status !== 'tepercaya' ||
            !publisher.kunci.some(item => item.sidikJari === replacement.sidikJari)) {
          throw new Error('Referensi kunci pengganti pada riwayat rotasi tidak konsisten.');
        }
      }
    }
  }
  return store as TrustStoreNAS;
}

function lstatJikaAda(path: string): ReturnType<typeof safeFS.lstatSync> {
  try {
    return safeFS.lstatSync(path);
  } catch (error: any) {
    if (error?.code === 'ENOENT') return null;
    throw error;
  }
}

function siapkanRantaiDirektoriAman(direktori: string): void {
  const current = safePath.resolve(direktori);
  const parent = safePath.dirname(current);
  if (parent !== current) siapkanRantaiDirektoriAman(parent);
  let stat = lstatJikaAda(current);
  if (!stat) {
    safeFS.mkdirSync(current, { recursive: false });
    stat = lstatJikaAda(current);
  }
  if (!stat || !stat.isDirectory() || stat.isSymbolicLink()) {
    throw new Error('Rantai direktori trust store NAS mengandung lokasi hilang atau tautan simbolik.');
  }
}

function bacaStore(lokasi: string): TrustStoreNAS {
  const path = safePath.resolve(lokasi);
  const stat = lstatJikaAda(path);
  if (!stat) return storeKosong();
  if (!stat.isFile() || stat.isSymbolicLink() || stat.size > BATAS_BYTE) {
    throw new Error('Berkas trust store NAS bukan berkas biasa atau melebihi 4 MiB.');
  }
  return validasiStore(JSON.parse(safeFS.readFileSync(path)));
}

/** Menyimpan seluruh dokumen melalui berkas sementara satu filesystem lalu rename atomik. */
function simpanStore(lokasi: string, store: TrustStoreNAS): void {
  const target = safePath.resolve(lokasi);
  const induk = safePath.dirname(target);
  siapkanRantaiDirektoriAman(induk);
  const statTarget = lstatJikaAda(target);
  if (statTarget && (!statTarget.isFile() || statTarget.isSymbolicLink())) {
    throw new Error('Lokasi trust store NAS tidak boleh berupa tautan simbolik atau direktori.');
  }
  const tempDir = safeFS.mkdtempSync(safePath.join(induk, '.nas-trust-store-'));
  try {
    const tempFile = safePath.join(tempDir, 'trust-store.json');
    safeFS.writeFileSync(tempFile, JSON.stringify(store, null, 2) + '\n', 'utf8');
    safeFS.chmodSync(tempFile, 0o600);
    safeFS.renameSync(tempFile, target);
  } finally {
    safeFS.rmSync(tempDir, { recursive: true, force: true });
  }
}

function temukanPenerbit(store: TrustStoreNAS, id: string): PenerbitTerdaftarNAS | undefined {
  return store.penerbit.find(item => item.id === id);
}

function pastikanFingerprintBelumDipakai(store: TrustStoreNAS, fingerprint: string, id: string): void {
  for (const publisher of store.penerbit) {
    for (const key of publisher.kunci) {
      if (key.sidikJari === fingerprint && publisher.id !== id) {
        throw new Error('Fingerprint kunci sudah terikat pada identitas penerbit lain.');
      }
    }
  }
}

/** Menambahkan kunci hanya atas instruksi eksplisit administrator/pemanggil tepercaya. */
export function percayaKunciPenerbitNAS(
  lokasiTrustStore: string,
  idPenerbit: string,
  kunciPublikPEM: string,
): { sukses: boolean; sidikJari?: string; pesan: string } {
  try {
    if (!idValid(idPenerbit)) throw new Error('ID penerbit harus berisi 1–160 karakter.');
    if (typeof kunciPublikPEM !== 'string' || !kunciPublikPEM.includes('PUBLIC KEY')) {
      throw new Error('Kunci publik penerbit harus berupa PEM.');
    }
    const store = bacaStore(lokasiTrustStore);
    const fingerprint = sidikJari(kunciPublikPEM);
    pastikanFingerprintBelumDipakai(store, fingerprint, idPenerbit);
    const publisher = temukanPenerbit(store, idPenerbit) ?? { id: idPenerbit, kunci: [] };
    const existing = publisher.kunci.find(key => key.sidikJari === fingerprint);
    if (existing) {
      if (existing.status !== 'tepercaya') throw new Error('Kunci yang pernah dicabut atau dirotasi tidak dapat dipercaya ulang melalui operasi tambah biasa.');
      return { sukses: true, sidikJari: fingerprint, pesan: 'Kunci penerbit sudah terdaftar dan tepercaya.' };
    }
    publisher.kunci.push({
      sidikJari: fingerprint,
      kunciPublikPEM,
      status: 'tepercaya',
      ditambahkanPada: waktuUTC(),
    });
    if (!temukanPenerbit(store, idPenerbit)) store.penerbit.push(publisher);
    store.penerbit.sort((a, b) => a.id.localeCompare(b.id, 'id'));
    simpanStore(lokasiTrustStore, store);
    return { sukses: true, sidikJari: fingerprint, pesan: 'Kunci penerbit berhasil ditambahkan ke trust store NAS.' };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  }
}

/** Mencabut satu kunci; pencabutan bersifat terminal dan tidak menghapus jejak audit. */
export function cabutKunciPenerbitNAS(
  lokasiTrustStore: string,
  idPenerbit: string,
  fingerprint: string,
  alasan = 'Dicabut oleh administrator.',
): { sukses: boolean; pesan: string } {
  try {
    if (!idValid(idPenerbit) || !/^[a-f0-9]{64}$/i.test(fingerprint)) throw new Error('Identitas penerbit atau fingerprint tidak valid.');
    if (typeof alasan !== 'string' || !alasan.trim() || alasan.length > 500) throw new Error('Alasan pencabutan harus berisi 1–500 karakter.');
    const store = bacaStore(lokasiTrustStore);
    const publisher = temukanPenerbit(store, idPenerbit);
    const key = publisher?.kunci.find(item => item.sidikJari === fingerprint.toLowerCase());
    if (!key) throw new Error('Kunci penerbit tidak ditemukan.');
    if (key.status === 'dicabut') return { sukses: true, pesan: 'Kunci penerbit sudah dicabut.' };
    key.status = 'dicabut';
    key.dicabutPada = waktuUTC();
    key.alasanPencabutan = alasan.trim();
    delete key.digantiDengan;
    simpanStore(lokasiTrustStore, store);
    return { sukses: true, pesan: 'Kunci penerbit berhasil dicabut.' };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  }
}

/** Rotasi hanya diterima jika kunci lama masih tepercaya dan menandatangani pernyataan rotasi. */
export function rotasiKunciPenerbitNAS(
  lokasiTrustStore: string,
  pernyataan: PernyataanRotasiKunciNAS,
): { sukses: boolean; sidikJariBaru?: string; pesan: string } {
  try {
    if (!pernyataan || !idValid(pernyataan.idPenerbit)) throw new Error('Identitas pada pernyataan rotasi tidak valid.');
    const store = bacaStore(lokasiTrustStore);
    const publisher = temukanPenerbit(store, pernyataan.idPenerbit);
    const oldFingerprint = pernyataan.sidikJariKunciLama?.toLowerCase();
    const oldKey = publisher?.kunci.find(key => key.sidikJari === oldFingerprint);
    if (!oldKey || oldKey.status !== 'tepercaya') throw new Error('Rotasi ditolak: kunci lama tidak berstatus tepercaya.');
    const verified = verifikasiPernyataanRotasiKunciNAS(pernyataan, oldKey.kunciPublikPEM);
    if (!verified.valid) throw new Error('Rotasi ditolak: ' + verified.pesan);
    const newFingerprint = pernyataan.sidikJariKunciBaru.toLowerCase();
    pastikanFingerprintBelumDipakai(store, newFingerprint, pernyataan.idPenerbit);
    const already = publisher!.kunci.find(key => key.sidikJari === newFingerprint);
    if (already) throw new Error('Kunci baru sudah terdaftar; rotasi tidak dapat diterapkan ulang.');
    oldKey.status = 'dirotasi';
    oldKey.digantiDengan = newFingerprint;
    publisher!.kunci.push({
      sidikJari: newFingerprint,
      kunciPublikPEM: pernyataan.kunciPublikBaruPEM,
      status: 'tepercaya',
      ditambahkanPada: waktuUTC(),
    });
    simpanStore(lokasiTrustStore, store);
    return { sukses: true, sidikJariBaru: newFingerprint, pesan: 'Rotasi kunci penerbit berhasil; kunci baru kini tepercaya.' };
  } catch (error: any) {
    return { sukses: false, pesan: error?.message || String(error) };
  }
}

/** Mengambil PEM hanya jika pasangan ID dan fingerprint masih berstatus tepercaya. */
export function ambilKunciPublikTepercayaNAS(
  lokasiTrustStore: string,
  idPenerbit: string,
  fingerprint: string,
): { tepercaya: boolean; kunciPublikPEM?: string; pesan: string } {
  try {
    if (!idValid(idPenerbit) || !/^[a-f0-9]{64}$/i.test(fingerprint)) throw new Error('Identitas penerbit atau fingerprint tidak valid.');
    const store = bacaStore(lokasiTrustStore);
    const publisher = temukanPenerbit(store, idPenerbit);
    const key = publisher?.kunci.find(item => item.sidikJari === fingerprint.toLowerCase());
    if (!key || key.status !== 'tepercaya') {
      return { tepercaya: false, pesan: 'Kunci penerbit tidak ditemukan, sudah dicabut, atau sudah dirotasi.' };
    }
    return { tepercaya: true, kunciPublikPEM: key.kunciPublikPEM, pesan: 'Kunci penerbit terdaftar sebagai tepercaya.' };
  } catch (error: any) {
    return { tepercaya: false, pesan: error?.message || String(error) };
  }
}

/** Membaca trust store untuk antarmuka audit; hasil baru dan tidak membocorkan kunci privat. */
export function bacaTrustStoreNAS(lokasiTrustStore: string): TrustStoreNAS {
  return bacaStore(lokasiTrustStore);
}
