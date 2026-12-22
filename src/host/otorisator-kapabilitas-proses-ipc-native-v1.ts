/**
 * Fase 519 — otorisasi kapabilitas proses untuk IPC native NUSANTARA v1.
 *
 * Otorisasi selalu memakai konteks proses yang dipasok kernel/host tepercaya.
 * Klaim administrator atau daftar kapabilitas dari renderer tidak diterima.
 * Kebijakan default-deny dan dibatasi pada layanan/metode yang dikenal.
 */
import type { SesiTepercayaIPCNativeV1 } from './dispatcher-ipc-layanan-sistem-native-v1';
import type { LayananIPCNativeV1, PermintaanIPCNativeV1 } from './kontrak-ipc-layanan-sistem-native-v1';

export type KapabilitasIPCNativeV1 =
  | 'jaringan.baca' | 'jaringan.ubah'
  | 'perangkat.baca'
  | 'keamanan.baca' | 'keamanan.audit'
  | 'paket.baca'
  | 'daya.baca';

export interface KonteksProsesTerpercayaIPCNativeV1 {
  readonly idSesi: string;
  readonly subjek: string;
  readonly idProses: number;
  /** Generasi monotonik dari kernel; mencegah PID reuse. */
  readonly generasiProses: string;
  /** Kapabilitas efektif yang telah diberikan oleh kernel/otoritas tepercaya. */
  readonly kapabilitas: readonly KapabilitasIPCNativeV1[];
  /** Hanya berasal dari kebijakan OS/admin, tidak boleh dari aplikasi. */
  readonly administratorDisahkan: boolean;
  readonly dicabut?: boolean;
}

export interface PenyediaOtorisasiIPCNativeV1 {
  bacaKonteksProsesTerpercaya(sesi: SesiTepercayaIPCNativeV1): Promise<KonteksProsesTerpercayaIPCNativeV1 | null>;
  sekarang?(): number;
}

interface Aturan {
  readonly kapabilitas: KapabilitasIPCNativeV1;
  readonly wajibAdministrator?: boolean;
  readonly hanyaBaca?: boolean;
}

const ATURAN = Object.freeze({
  jaringan: Object.freeze({
    kapabilitas: { kapabilitas: 'jaringan.baca', hanyaBaca: true },
    daftarPerangkat: { kapabilitas: 'jaringan.baca', hanyaBaca: true },
    bacaKonfigurasi: { kapabilitas: 'jaringan.baca', hanyaBaca: true },
    aturRadio: { kapabilitas: 'jaringan.ubah', wajibAdministrator: true },
    aturKonfigurasi: { kapabilitas: 'jaringan.ubah', wajibAdministrator: true },
  }),
  perangkat: Object.freeze({
    kapabilitas: { kapabilitas: 'perangkat.baca', hanyaBaca: true },
    inventaris: { kapabilitas: 'perangkat.baca', hanyaBaca: true },
  }),
  keamanan: Object.freeze({
    kapabilitas: { kapabilitas: 'keamanan.baca', hanyaBaca: true },
    bacaStatus: { kapabilitas: 'keamanan.baca', hanyaBaca: true },
    mintaAudit: { kapabilitas: 'keamanan.audit', wajibAdministrator: true },
  }),
  paket: Object.freeze({
    kapabilitas: { kapabilitas: 'paket.baca', hanyaBaca: true },
    daftar: { kapabilitas: 'paket.baca', hanyaBaca: true },
  }),
  daya: Object.freeze({
    kapabilitas: { kapabilitas: 'daya.baca', hanyaBaca: true },
    baca: { kapabilitas: 'daya.baca', hanyaBaca: true },
  }),
} satisfies Readonly<Record<LayananIPCNativeV1, Readonly<Record<string, Aturan>>>>);

const IDAMAN = /^[A-Za-z0-9_-]{8,128}$/;
const KAPABILITAS_VALID = new Set<KapabilitasIPCNativeV1>([
  'jaringan.baca', 'jaringan.ubah', 'perangkat.baca',
  'keamanan.baca', 'keamanan.audit', 'paket.baca', 'daya.baca',
]);

function konteksValid(v: KonteksProsesTerpercayaIPCNativeV1 | null): v is KonteksProsesTerpercayaIPCNativeV1 {
  return !!v &&
    typeof v.idSesi === 'string' && IDAMAN.test(v.idSesi) &&
    typeof v.subjek === 'string' && v.subjek.trim().length > 0 && v.subjek.length <= 160 &&
    Number.isSafeInteger(v.idProses) && v.idProses >= 0 &&
    typeof v.generasiProses === 'string' && IDAMAN.test(v.generasiProses) &&
    Array.isArray(v.kapabilitas) && v.kapabilitas.length <= KAPABILITAS_VALID.size &&
    v.kapabilitas.every(k => KAPABILITAS_VALID.has(k)) &&
    typeof v.administratorDisahkan === 'boolean' &&
    (v.dicabut === undefined || typeof v.dicabut === 'boolean');
}

/** Menghasilkan fungsi izinkan() yang dapat dipasang langsung pada dispatcher Fase 515. */
export function buatOtorisatorKapabilitasProsesIPCNativeV1(penyedia: PenyediaOtorisasiIPCNativeV1) {
  // Satu sesi terikat ke satu pasangan PID+generasi, bukan generasi saja.
  // Ini mencegah sesi yang sama berpindah ke proses lain tanpa autentikasi baru.
  const sesiIdentitasProses = new Map<string, string>();
  // PID hanya boleh dimiliki satu pasangan sesi+generasi pada satu waktu.
  const prosesPemilik = new Map<string, string>();

  return Object.freeze({
    async izinkan(
      sesi: SesiTepercayaIPCNativeV1,
      layanan: LayananIPCNativeV1,
      metode: string,
    ): Promise<boolean> {
      if (!sesi || typeof sesi.idSesi !== 'string' || !IDAMAN.test(sesi.idSesi) ||
          typeof sesi.subjek !== 'string' || sesi.subjek.trim().length === 0) return false;

      const aturan = (ATURAN as Readonly<Record<LayananIPCNativeV1, Readonly<Record<string, Aturan>>>>)[layanan]?.[metode];
      if (!aturan) return false;

      let proses: KonteksProsesTerpercayaIPCNativeV1 | null;
      try { proses = await penyedia.bacaKonteksProsesTerpercaya(sesi); }
      catch { return false; }
      if (!konteksValid(proses) || proses.dicabut === true ||
          proses.idSesi !== sesi.idSesi || proses.subjek !== sesi.subjek) return false;

      // Identitas proses adalah pasangan PID+generasi. Mengikat sesi hanya ke
      // generasi membuka celah bila provider keliru mengembalikan PID lain
      // dengan token generasi yang sama.
      const kunciPid = String(proses.idProses);
      const identitasProses = `${kunciPid}:${proses.generasiProses}`;
      const pemilikProses = `${sesi.idSesi}:${proses.generasiProses}`;
      const identitasLama = sesiIdentitasProses.get(sesi.idSesi);
      const pemilikLama = prosesPemilik.get(kunciPid);
      if (identitasLama !== undefined && identitasLama !== identitasProses) return false;
      if (pemilikLama !== undefined && pemilikLama !== pemilikProses) return false;
      sesiIdentitasProses.set(sesi.idSesi, identitasProses);
      prosesPemilik.set(kunciPid, pemilikProses);

      if (!proses.kapabilitas.includes(aturan.kapabilitas)) return false;
      if (aturan.wajibAdministrator && !proses.administratorDisahkan) return false;
      return true;
    },

    cabutSesi(idSesi: string): void {
      if (!IDAMAN.test(idSesi)) return;
      sesiIdentitasProses.delete(idSesi);
      for (const [pid, pemilik] of prosesPemilik) {
        if (pemilik.startsWith(`${idSesi}:`)) prosesPemilik.delete(pid);
      }
    },

    bersihkan(): void {
      sesiIdentitasProses.clear();
      prosesPemilik.clear();
    },
  });
}
