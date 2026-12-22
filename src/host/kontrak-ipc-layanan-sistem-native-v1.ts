/**
 * Fase 514 — kontrak pesan IPC layanan sistem native NUSANTARA v1.
 *
 * Modul ini netral transport: tidak mengimpor WebSocket, Node, Linux, atau
 * API platform. Identitas sesi dan otorisasi TIDAK berasal dari renderer;
 * host tepercaya harus menambahkan konteks tersebut setelah validasi.
 */
export const BATAS_IPC_SISTEM_V1 = Object.freeze({
  versi: 1 as const,
  ukuranMaksimumByte: 64 * 1024,
  jumlahArgumenMaksimum: 4,
  kedalamanMaksimum: 8,
  jumlahElemenMaksimum: 64,
  panjangTeksMaksimum: 4096,
});

export type LayananIPCNativeV1 = 'jaringan' | 'perangkat' | 'keamanan' | 'paket' | 'daya';

export interface PermintaanIPCNativeV1 {
  tipe: 'sistem:permintaan';
  versiProtokol: 1;
  id: string;
  layanan: LayananIPCNativeV1;
  metode: string;
  argumen: readonly unknown[];
  alasan?: string;
}

export interface ResponsIPCNativeV1 {
  tipe: 'sistem:respons';
  versiProtokol: 1;
  id: string;
  berhasil: boolean;
  data?: unknown;
  galat?: { kode: 'PERMINTAAN_TIDAK_VALID' | 'TIDAK_DIDUKUNG' | 'TIDAK_DIOTORISASI' | 'SESI_TIDAK_VALID' | 'WAKTU_HABIS' | 'GAGAL'; pesan: string };
}

export type HasilValidasiIPCNativeV1 =
  | { valid: true; permintaan: PermintaanIPCNativeV1 }
  | { valid: false; alasan: string };

const METODE: Readonly<Record<LayananIPCNativeV1, readonly string[]>> = Object.freeze({
  jaringan: ['kapabilitas', 'daftarPerangkat', 'bacaKonfigurasi', 'aturRadio', 'aturKonfigurasi'],
  perangkat: ['kapabilitas', 'inventaris'],
  keamanan: ['kapabilitas', 'bacaStatus', 'mintaAudit'],
  paket: ['kapabilitas', 'daftar'],
  daya: ['kapabilitas', 'baca'],
});
const METODE_MUTASI = new Set(['aturRadio', 'aturKonfigurasi', 'mintaAudit']);
const KUNCI_DILARANG = new Set(['__proto__', 'prototype', 'constructor']);

function objekPolos(nilai: unknown): nilai is Record<string, unknown> {
  if (!nilai || typeof nilai !== 'object' || Array.isArray(nilai)) return false;
  const proto = Object.getPrototypeOf(nilai);
  return proto === Object.prototype || proto === null;
}

function nilaiJsonValid(nilai: unknown, kedalaman = 0): boolean {
  if (kedalaman > BATAS_IPC_SISTEM_V1.kedalamanMaksimum) return false;
  if (nilai === null || typeof nilai === 'boolean') return true;
  if (typeof nilai === 'number') return Number.isFinite(nilai);
  if (typeof nilai === 'string') return nilai.length <= BATAS_IPC_SISTEM_V1.panjangTeksMaksimum;
  if (Array.isArray(nilai)) {
    return nilai.length <= BATAS_IPC_SISTEM_V1.jumlahElemenMaksimum &&
      nilai.every(item => nilaiJsonValid(item, kedalaman + 1));
  }
  if (!objekPolos(nilai)) return false;
  const entri = Object.entries(nilai);
  return entri.length <= BATAS_IPC_SISTEM_V1.jumlahElemenMaksimum &&
    entri.every(([kunci, isi]) => !KUNCI_DILARANG.has(kunci) &&
      kunci.length > 0 && kunci.length <= 128 && nilaiJsonValid(isi, kedalaman + 1));
}

function byteJson(nilai: unknown): number {
  try {
    return new TextEncoder().encode(JSON.stringify(nilai)).byteLength;
  } catch {
    return Number.POSITIVE_INFINITY;
  }
}

/** Validasi sintaks, versi, ukuran, bentuk JSON, dan allowlist metode. */
export function validasiPermintaanIPCNativeV1(nilai: unknown): HasilValidasiIPCNativeV1 {
  if (!objekPolos(nilai)) return { valid: false, alasan: 'Pesan harus berupa objek JSON polos.' };
  const kunciDiizinkan = new Set(['tipe', 'versiProtokol', 'id', 'layanan', 'metode', 'argumen', 'alasan']);
  if (Object.keys(nilai).some(k => !kunciDiizinkan.has(k))) {
    return { valid: false, alasan: 'Pesan memuat properti yang tidak dikenal.' };
  }
  if (byteJson(nilai) > BATAS_IPC_SISTEM_V1.ukuranMaksimumByte) {
    return { valid: false, alasan: 'Ukuran pesan melampaui batas 64 KiB.' };
  }
  if (nilai.tipe !== 'sistem:permintaan' || nilai.versiProtokol !== 1) {
    return { valid: false, alasan: 'Tipe pesan atau versi protokol tidak didukung.' };
  }
  if (typeof nilai.id !== 'string' || !/^[A-Za-z0-9_-]{1,64}$/.test(nilai.id)) {
    return { valid: false, alasan: 'ID korelasi tidak valid.' };
  }
  if (typeof nilai.layanan !== 'string' || !Object.prototype.hasOwnProperty.call(METODE, nilai.layanan)) {
    return { valid: false, alasan: 'Layanan sistem tidak dikenal.' };
  }
  const layanan = nilai.layanan as LayananIPCNativeV1;
  if (typeof nilai.metode !== 'string' || !METODE[layanan].includes(nilai.metode)) {
    return { valid: false, alasan: 'Metode layanan tidak diizinkan.' };
  }
  if (!Array.isArray(nilai.argumen) || nilai.argumen.length > BATAS_IPC_SISTEM_V1.jumlahArgumenMaksimum ||
      !nilaiJsonValid(nilai.argumen)) {
    return { valid: false, alasan: 'Argumen tidak valid atau melampaui batas.' };
  }
  if (METODE_MUTASI.has(nilai.metode)) {
    if (typeof nilai.alasan !== 'string' || nilai.alasan.trim().length < 8 || nilai.alasan.length > 240) {
      return { valid: false, alasan: 'Operasi perubahan memerlukan alasan 8–240 karakter.' };
    }
  } else if (nilai.alasan !== undefined) {
    return { valid: false, alasan: 'Alasan hanya boleh dikirim untuk operasi perubahan.' };
  }
  return { valid: true, permintaan: nilai as unknown as PermintaanIPCNativeV1 };
}
