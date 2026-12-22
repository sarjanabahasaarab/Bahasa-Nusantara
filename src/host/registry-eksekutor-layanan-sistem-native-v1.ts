/**
 * Fase 516 — registry eksekutor layanan sistem native NUSANTARA v1.
 * Registry ini hanya memanggil operasi yang terdaftar secara eksplisit.
 * Tidak ada refleksi/dynamic dispatch, shell, DBus, atau API OS host.
 */
import {
  hasilLayananValid,
  type KonfigurasiJaringan,
  type KonteksPermintaanNative,
  type LayananSistemNusantaraV1,
  type PermintaanMutasiNative,
} from '../desktop/settings/kontrak-layanan-sistem-nusantara-v1';
import type {
  KonteksEksekusiIPCNativeV1,
  DependensiDispatcherIPCNativeV1,
} from './dispatcher-ipc-layanan-sistem-native-v1';
import type { PermintaanIPCNativeV1 } from './kontrak-ipc-layanan-sistem-native-v1';

export interface OpsiRegistryEksekutorNativeV1 {
  readonly layanan: LayananSistemNusantaraV1;
}

type HasilOperasi = {
  berhasil: true;
  data: unknown;
  idPermintaan: string;
} | {
  berhasil: false;
  kode: string;
  pesan: string;
  idPermintaan: string;
};

const METODE_TERDAFTAR = Object.freeze({
  jaringan: ['kapabilitas', 'daftarPerangkat', 'bacaKonfigurasi', 'aturRadio', 'aturKonfigurasi'],
  perangkat: ['kapabilitas', 'inventaris'],
  keamanan: ['kapabilitas', 'bacaStatus', 'mintaAudit'],
  paket: ['kapabilitas', 'daftar'],
  daya: ['kapabilitas', 'baca'],
} as const);

function gagal(idPermintaan: string, kode: string, pesan: string): HasilOperasi {
  return { berhasil: false, kode, pesan, idPermintaan };
}
function teks(v: unknown, max = 128): v is string {
  return typeof v === 'string' && v.trim().length > 0 && v.length <= max;
}
function idPerangkat(v: unknown): v is string {
  return teks(v, 128) && /^[A-Za-z0-9_.:-]+$/.test(v);
}
function ipv4(v: unknown): v is string {
  if (typeof v !== 'string') return false;
  const bagian = v.split('.');
  return bagian.length === 4 && bagian.every(x => /^\d{1,3}$/.test(x) && Number(x) <= 255);
}
function konfigurasiValid(v: unknown): v is KonfigurasiJaringan {
  if (!v || typeof v !== 'object' || Array.isArray(v)) return false;
  const x = v as Record<string, unknown>;
  if (Object.keys(x).some(k => !['alamatIpv4', 'gatewayIpv4', 'dns', 'modeAlamat'].includes(k))) return false;
  if (x.modeAlamat !== 'otomatis' && x.modeAlamat !== 'manual') return false;
  if (x.alamatIpv4 !== undefined && !ipv4(x.alamatIpv4)) return false;
  if (x.gatewayIpv4 !== undefined && !ipv4(x.gatewayIpv4)) return false;
  if (x.dns !== undefined && (!Array.isArray(x.dns) || x.dns.length > 8 || !x.dns.every(ipv4))) return false;
  if (x.modeAlamat === 'manual' && (!ipv4(x.alamatIpv4) || !ipv4(x.gatewayIpv4))) return false;
  return true;
}
function kapabilitasValid(v: unknown): v is { tersedia: boolean; versiKontrak: 1; operasi: readonly string[]; alasan?: string } {
  if (!v || typeof v !== 'object' || Array.isArray(v)) return false;
  const x = v as Record<string, unknown>;
  return typeof x.tersedia === 'boolean' && x.versiKontrak === 1 &&
    Array.isArray(x.operasi) && x.operasi.length <= 64 &&
    x.operasi.every(y => typeof y === 'string' && y.length <= 80) &&
    (x.alasan === undefined || (typeof x.alasan === 'string' && x.alasan.length <= 240));
}
function hasilValid(v: unknown, id: string): v is HasilOperasi {
  if (!hasilLayananValid(v) || v.idPermintaan !== id) return false;
  // Hasil domain yang gagal harus melempar agar dispatcher mencatat audit gagal,
  // bukan membungkus kegagalan layanan sebagai respons IPC berhasil.
  if (v.berhasil === false) throw new Error('SERVICE_OPERATION_FAILED');
  return true;
}

function konteks(ctx: KonteksEksekusiIPCNativeV1): KonteksPermintaanNative {
  return { idPermintaan: ctx.idPermintaan, idSesi: ctx.idSesi };
}
function mutasi(ctx: KonteksEksekusiIPCNativeV1): PermintaanMutasiNative | null {
  if (!ctx.alasan || ctx.alasan.trim().length < 8 || ctx.alasan.length > 240) return null;
  return { ...konteks(ctx), alasan: ctx.alasan };
}

/** Membuat fungsi eksekusi yang dapat langsung dipasang pada dispatcher Fase 515. */
export function buatRegistryEksekutorLayananNativeV1(
  opsi: OpsiRegistryEksekutorNativeV1,
): Pick<DependensiDispatcherIPCNativeV1, 'eksekusi'> {
  const layanan = opsi.layanan;

  async function periksaKapabilitas(
    nama: keyof typeof METODE_TERDAFTAR,
    metode: string,
    baca: (() => Promise<unknown>) | undefined,
    id: string,
  ): Promise<HasilOperasi | null> {
    if (!baca) return gagal(id, 'TIDAK_DIDUKUNG', `Layanan ${nama} belum tersedia pada host ini.`);
    let nilai: unknown;
    try { nilai = await baca(); } catch {
      return gagal(id, 'GAGAL', `Kapabilitas layanan ${nama} gagal dibaca.`);
    }
    if (!kapabilitasValid(nilai)) return gagal(id, 'GAGAL', 'Respons kapabilitas layanan tidak valid.');
    if (metode === 'kapabilitas') return null;
    if (!nilai.tersedia) return gagal(id, 'TIDAK_DIDUKUNG', nilai.alasan ?? `Layanan ${nama} tidak tersedia.`);
    if (!nilai.operasi.includes(metode)) {
      return gagal(id, 'TIDAK_DIDUKUNG', `Operasi ${nama}.${metode} tidak diumumkan oleh layanan.`);
    }
    return null;
  }

  return Object.freeze({
    async eksekusi(permintaan: PermintaanIPCNativeV1, ctx: KonteksEksekusiIPCNativeV1): Promise<unknown> {
      const { layanan: nama, metode, argumen } = permintaan;
      const id = ctx.idPermintaan;
      if (!(METODE_TERDAFTAR[nama] as readonly string[]).includes(metode)) {
        return gagal(id, 'TIDAK_DIDUKUNG', 'Operasi tidak terdaftar pada registry native.');
      }
      if (ctx.signal.aborted) return gagal(id, 'GAGAL', 'Operasi dibatalkan sebelum dijalankan.');

      switch (nama) {
        case 'jaringan': {
          const s = layanan.jaringan;
          const cek = await periksaKapabilitas('jaringan', metode, s ? () => s.kapabilitas() : undefined, id);
          if (cek) return cek;
          if (!s) return gagal(id, 'TIDAK_DIDUKUNG', 'Layanan jaringan tidak tersedia.');
          let hasil: unknown;
          if (metode === 'kapabilitas') hasil = await s.kapabilitas();
          else if (metode === 'daftarPerangkat' && argumen.length === 0) hasil = await s.daftarPerangkat(konteks(ctx));
          else if (metode === 'bacaKonfigurasi' && argumen.length === 1 && idPerangkat(argumen[0])) hasil = await s.bacaKonfigurasi(argumen[0], konteks(ctx));
          else if (metode === 'aturRadio' && argumen.length === 2 && idPerangkat(argumen[0]) && typeof argumen[1] === 'boolean') {
            const req = mutasi(ctx); if (!req) return gagal(id, 'INPUT_TIDAK_VALID', 'Alasan mutasi tidak valid.');
            hasil = await s.aturRadio(argumen[0], argumen[1], req);
          } else if (metode === 'aturKonfigurasi' && argumen.length === 2 && idPerangkat(argumen[0]) && konfigurasiValid(argumen[1])) {
            const req = mutasi(ctx); if (!req) return gagal(id, 'INPUT_TIDAK_VALID', 'Alasan mutasi tidak valid.');
            hasil = await s.aturKonfigurasi(argumen[0], argumen[1], req);
          } else return gagal(id, 'INPUT_TIDAK_VALID', 'Argumen operasi jaringan tidak sesuai kontrak.');
          return metode === 'kapabilitas' ? { berhasil: true, data: hasil, idPermintaan: id } :
            hasilValid(hasil, id) ? hasil : gagal(id, 'GAGAL', 'Envelope hasil layanan jaringan tidak valid.');
        }
        case 'perangkat': {
          const s = layanan.perangkat;
          const cek = await periksaKapabilitas('perangkat', metode, s ? () => s.kapabilitas() : undefined, id);
          if (cek) return cek;
          if (!s) return gagal(id, 'TIDAK_DIDUKUNG', 'Layanan perangkat tidak tersedia.');
          if (metode === 'kapabilitas') return { berhasil: true, data: await s.kapabilitas(), idPermintaan: id };
          if (metode !== 'inventaris' || argumen.length !== 0) return gagal(id, 'INPUT_TIDAK_VALID', 'Operasi inventaris tidak menerima argumen.');
          const hasil = await s.inventaris(konteks(ctx));
          return hasilValid(hasil, id) ? hasil : gagal(id, 'GAGAL', 'Envelope hasil inventaris tidak valid.');
        }
        case 'keamanan': {
          const s = layanan.keamanan;
          const cek = await periksaKapabilitas('keamanan', metode, s ? () => s.kapabilitas() : undefined, id);
          if (cek) return cek;
          if (!s) return gagal(id, 'TIDAK_DIDUKUNG', 'Layanan keamanan tidak tersedia.');
          if (metode === 'kapabilitas') return { berhasil: true, data: await s.kapabilitas(), idPermintaan: id };
          if (metode === 'bacaStatus' && argumen.length === 0) {
            const hasil = await s.bacaStatus(konteks(ctx));
            return hasilValid(hasil, id) ? hasil : gagal(id, 'GAGAL', 'Envelope status keamanan tidak valid.');
          }
          if (metode === 'mintaAudit' && argumen.length === 1 && Array.isArray(argumen[0]) &&
              argumen[0].length > 0 && argumen[0].length <= 16 && argumen[0].every(x => teks(x, 64))) {
            const req = mutasi(ctx); if (!req) return gagal(id, 'INPUT_TIDAK_VALID', 'Alasan audit tidak valid.');
            const hasil = await s.mintaAudit(argumen[0] as string[], req);
            return hasilValid(hasil, id) ? hasil : gagal(id, 'GAGAL', 'Envelope permintaan audit tidak valid.');
          }
          return gagal(id, 'INPUT_TIDAK_VALID', 'Argumen operasi keamanan tidak sesuai kontrak.');
        }
        case 'paket': {
          const s = layanan.paket;
          const cek = await periksaKapabilitas('paket', metode, s ? () => s.kapabilitas() : undefined, id);
          if (cek) return cek;
          if (!s) return gagal(id, 'TIDAK_DIDUKUNG', 'Layanan paket tidak tersedia.');
          if (metode !== 'daftar' || argumen.length !== 0) {
            if (metode === 'kapabilitas') return { berhasil: true, data: await s.kapabilitas(), idPermintaan: id };
            return gagal(id, 'INPUT_TIDAK_VALID', 'Operasi daftar paket tidak menerima argumen.');
          }
          const hasil = await s.daftar(konteks(ctx));
          return hasilValid(hasil, id) ? hasil : gagal(id, 'GAGAL', 'Envelope daftar paket tidak valid.');
        }
        case 'daya': {
          const s = layanan.daya;
          const cek = await periksaKapabilitas('daya', metode, s ? () => s.kapabilitas() : undefined, id);
          if (cek) return cek;
          if (!s) return gagal(id, 'TIDAK_DIDUKUNG', 'Layanan daya tidak tersedia.');
          if (metode !== 'baca' || argumen.length !== 0) {
            if (metode === 'kapabilitas') return { berhasil: true, data: await s.kapabilitas(), idPermintaan: id };
            return gagal(id, 'INPUT_TIDAK_VALID', 'Operasi baca daya tidak menerima argumen.');
          }
          const hasil = await s.baca(konteks(ctx));
          return hasilValid(hasil, id) ? hasil : gagal(id, 'GAGAL', 'Envelope status daya tidak valid.');
        }
      }
    },
  });
}
