/**
 * Fase 515 — dispatcher IPC native NUSANTARA v1.
 *
 * Orkestrator ini tidak menganggap renderer sebagai sumber identitas/izin.
 * Host wajib menyuntikkan pembaca sesi tepercaya, pemeriksa otorisasi,
 * eksekutor layanan, dan penyimpanan audit yang persisten.
 */
import {
  validasiPermintaanIPCNativeV1,
  type PermintaanIPCNativeV1,
  type ResponsIPCNativeV1,
} from './kontrak-ipc-layanan-sistem-native-v1';

export interface SesiTepercayaIPCNativeV1 {
  readonly idSesi: string;
  readonly subjek: string;
}

export type StatusAuditIPCNativeV1 = 'ditolak' | 'dimulai' | 'berhasil' | 'gagal' | 'waktu_habis';

export interface EntriAuditIPCNativeV1 {
  readonly idPermintaan: string;
  readonly idSesi: string;
  readonly subjek: string;
  readonly layanan: PermintaanIPCNativeV1['layanan'];
  readonly metode: string;
  readonly alasan?: string;
  readonly status: StatusAuditIPCNativeV1;
  readonly waktu: string;
}

export interface KonteksEksekusiIPCNativeV1 {
  readonly idPermintaan: string;
  readonly idSesi: string;
  readonly subjek: string;
  readonly alasan?: string;
  readonly signal: AbortSignal;
}

export interface DependensiDispatcherIPCNativeV1 {
  /** Harus membaca sesi dari mekanisme autentikasi host, bukan payload renderer. */
  bacaSesiTepercaya(): Promise<SesiTepercayaIPCNativeV1 | null>;
  /** Kebijakan host memeriksa subjek, layanan, metode, dan hak istimewa. */
  izinkan(sesi: SesiTepercayaIPCNativeV1, layanan: PermintaanIPCNativeV1['layanan'], metode: string): Promise<boolean>;
  /** Implementasi host memetakan operasi allowlist ke layanan native yang nyata. */
  eksekusi(permintaan: PermintaanIPCNativeV1, konteks: KonteksEksekusiIPCNativeV1): Promise<unknown>;
  /** Audit harus persisten dan gagal-tertutup untuk semua permintaan. */
  tulisAudit(entri: EntriAuditIPCNativeV1): Promise<void>;
  batasWaktuMs?: number;
  sekarang?: () => Date;
}

const BATAS_WAKTU_DEFAULT_MS = 15_000;
const BATAS_WAKTU_MAKSIMUM_MS = 60_000;

function responsGagal(
  id: string,
  kode: NonNullable<ResponsIPCNativeV1['galat']>['kode'],
  pesan: string,
): ResponsIPCNativeV1 {
  return { tipe: 'sistem:respons', versiProtokol: 1, id, berhasil: false, galat: { kode, pesan } };
}

function sesiValid(sesi: SesiTepercayaIPCNativeV1 | null): sesi is SesiTepercayaIPCNativeV1 {
  return !!sesi &&
    typeof sesi.idSesi === 'string' && /^[A-Za-z0-9_-]{8,128}$/.test(sesi.idSesi) &&
    typeof sesi.subjek === 'string' && sesi.subjek.trim().length >= 1 && sesi.subjek.length <= 160;
}

export function buatDispatcherIPCNativeV1(dependensi: DependensiDispatcherIPCNativeV1) {
  const batasWaktu = Number.isInteger(dependensi.batasWaktuMs)
    ? Math.min(BATAS_WAKTU_MAKSIMUM_MS, Math.max(100, dependensi.batasWaktuMs as number))
    : BATAS_WAKTU_DEFAULT_MS;
  const sekarang = dependensi.sekarang ?? (() => new Date());

  async function audit(
    permintaan: PermintaanIPCNativeV1,
    sesi: SesiTepercayaIPCNativeV1,
    status: StatusAuditIPCNativeV1,
  ): Promise<void> {
    await dependensi.tulisAudit({
      idPermintaan: permintaan.id,
      idSesi: sesi.idSesi,
      subjek: sesi.subjek,
      layanan: permintaan.layanan,
      metode: permintaan.metode,
      ...(permintaan.alasan ? { alasan: permintaan.alasan } : {}),
      status,
      waktu: sekarang().toISOString(),
    });
  }

  return Object.freeze({
    async tangani(pesan: unknown): Promise<ResponsIPCNativeV1> {
      const validasi = validasiPermintaanIPCNativeV1(pesan);
      if (!validasi.valid) {
        const id = pesan && typeof pesan === 'object' && 'id' in pesan &&
          typeof (pesan as { id?: unknown }).id === 'string'
          ? (pesan as { id: string }).id.slice(0, 64) : 'tidak-valid';
        return responsGagal(id, 'PERMINTAAN_TIDAK_VALID', validasi.alasan);
      }
      const permintaan = validasi.permintaan;
      let sesi: SesiTepercayaIPCNativeV1 | null;
      try {
        sesi = await dependensi.bacaSesiTepercaya();
      } catch {
        return responsGagal(permintaan.id, 'SESI_TIDAK_VALID', 'Sesi tepercaya tidak dapat diverifikasi.');
      }
      if (!sesiValid(sesi)) {
        return responsGagal(permintaan.id, 'SESI_TIDAK_VALID', 'Sesi tepercaya tidak tersedia atau tidak valid.');
      }

      let diizinkan = false;
      try {
        diizinkan = await dependensi.izinkan(sesi, permintaan.layanan, permintaan.metode);
      } catch {
        diizinkan = false;
      }
      if (!diizinkan) {
        try { await audit(permintaan, sesi, 'ditolak'); } catch { /* penolakan tetap berlaku */ }
        return responsGagal(permintaan.id, 'TIDAK_DIOTORISASI', 'Sesi tidak memiliki izin untuk operasi ini.');
      }

      try {
        await audit(permintaan, sesi, 'dimulai');
      } catch {
        return responsGagal(permintaan.id, 'GAGAL', 'Operasi dihentikan karena audit awal tidak dapat disimpan.');
      }

      const controller = new AbortController();
      let timer: ReturnType<typeof setTimeout> | undefined;
      try {
        const operasi = dependensi.eksekusi(permintaan, {
          idPermintaan: permintaan.id,
          idSesi: sesi.idSesi,
          subjek: sesi.subjek,
          ...(permintaan.alasan ? { alasan: permintaan.alasan } : {}),
          signal: controller.signal,
        });
        const habisWaktu = new Promise<never>((_, reject) => {
          timer = setTimeout(() => {
            controller.abort();
            reject(new Error('IPC_TIMEOUT'));
          }, batasWaktu);
        });
        const data = await Promise.race([operasi, habisWaktu]);
        await audit(permintaan, sesi, 'berhasil');
        return { tipe: 'sistem:respons', versiProtokol: 1, id: permintaan.id, berhasil: true, data };
      } catch (galat) {
        const waktuHabis = galat instanceof Error && galat.message === 'IPC_TIMEOUT';
        try { await audit(permintaan, sesi, waktuHabis ? 'waktu_habis' : 'gagal'); } catch { /* jangan membuka detail audit */ }
        return responsGagal(
          permintaan.id,
          waktuHabis ? 'WAKTU_HABIS' : 'GAGAL',
          waktuHabis
            ? 'Permintaan melewati batas waktu; host harus memeriksa hasil operasi sebelum mencoba ulang.'
            : 'Layanan sistem gagal menjalankan permintaan.',
        );
      } finally {
        if (timer !== undefined) clearTimeout(timer);
      }
    },
  });
}
