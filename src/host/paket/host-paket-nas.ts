/**
 * Fase 342 — komposisi host native untuk layanan paket NAS.
 *
 * Modul ini menjadi titik sambung tunggal proses host. Seluruh kemampuan OS
 * (dialog berkas, otorisasi administrator, dan audit persisten) wajib diinjeksi
 * oleh executable host; renderer tidak dapat memasok implementasi tersebut.
 */
import { createHash, randomBytes } from 'node:crypto';
import { buatPencatatAuditNAS, type OpsiPencatatAuditNAS } from './audit-paket-nas';
import { diagnosisPemulihanArsipNAS } from './audit-paket-nas-recovery';
import { buatRencanaPemulihanArsipNAS, cocokkanArsipDenganRencanaNAS } from './audit-paket-nas-recovery-plan';
import { buatKonfirmasiPemulihanArsipAuditOS, periksaKesiapanDialogKonfirmasiArsipAuditOS } from './audit-paket-nas-native-confirmation-os';
import { buatPenyimpananAuditNASNode } from './audit-paket-nas-node';
import { buatPenyimpananArsipAuditNASNode } from './audit-paket-nas-archive-node';
import { rotasiJurnalAuditNAS, verifikasiArsipJurnalAuditNAS } from './audit-paket-nas-rotasi';
import { rencanakanRetensiAuditNAS, type KebijakanRetensiAuditNAS } from './audit-paket-nas-retention';
import { adalahArsipAuditTerenkripsi, dekripsiArsipAuditNAS, enkripsiArsipAuditNAS, type KunciArsipAuditNAS } from './audit-paket-nas-crypto';
import { buatProviderKunciArsipAuditLintasPlatform, type OpsiProviderKunciLintasPlatform, type StatusKesiapanKunciNAS } from './audit-paket-nas-key-provider-platform';
import { buatPengelolaSiklusKunciNAS } from './audit-paket-nas-key-lifecycle';
import { buatCadanganKunciArsipNAS, pulihkanCadanganKunciArsipNAS, PemulihanKunciDibatalkanError } from './audit-paket-nas-key-backup';
import { buatPenyimpananSiklusKunciNASNative, type OpsiNativeKeyLifecycleNAS } from './audit-paket-nas-key-lifecycle-native';
import {
  buatLayananHostNAS,
  type MesinPaketHostNAS,
  type OtorisasiHostNAS,
} from '../../paket/nas-host-service';
import { buatMesinPaketNASHost, type OpsiMesinPaketNASHost } from '../../paket/nas-host-runtime';
import { isAbsolute } from 'node:path';
import { buatPencatatPeristiwaKeamanan, type PenyimpanPeristiwaKeamanan } from '../keamanan/pencatat-peristiwa-keamanan';
import { buatPenyimpanPeristiwaKeamananNode } from '../keamanan/penyimpan-peristiwa-keamanan-node';

export interface DependensiHostPaketNAS {
  pilihBerkasNative: OpsiMesinPaketNASHost['pilihBerkasNative'];
  otorisasiAdministrator: OtorisasiHostNAS['autorisasiAdministrator'];
  /** Harus menulis ke log yang persisten dan dilindungi oleh OS. */
  catatAuditPersisten: OtorisasiHostNAS['catatAudit'];
  direktoriAplikasi: string;
  lokasiTrustStore: string;
  targetHost: OpsiMesinPaketNASHost['targetHost'];
  abiHost?: string;
  batasUkuranPaketByte?: number;
  /** Pemeriksaan izin khusus untuk membaca riwayat audit; default ditolak. */
  otorisasiBacaAudit?: () => Promise<boolean>;
  /** Adapter penyimpanan audit dari executable host tepercaya; opsional selama host lama bermigrasi. */
  penyimpananAudit?: OpsiPencatatAuditNAS;
  /** Jalur absolut tetap untuk adapter POSIX; jangan pernah diisi dari renderer. */
  lokasiJurnalAudit?: string;
  /** Penyimpan lintas-domain dari host tepercaya; bila dipasang, setiap operasi NAS juga dicatat di jurnal keamanan terpadu. */
  penyimpanPeristiwaKeamanan?: PenyimpanPeristiwaKeamanan;
  /** Jalur absolut jurnal keamanan persisten milik executable host; tidak boleh berasal dari renderer. */
  lokasiJurnalPeristiwaKeamanan?: string;
  /** Direktori arsip privat tetap dari konfigurasi executable host, bukan renderer. */
  lokasiDirektoriArsipAudit?: string;
  /** Izin admin khusus untuk melihat, memutar, atau memulihkan arsip audit; default ditolak. */
  otorisasiKelolaAudit?: () => Promise<boolean>;
  /** Kuota retensi dari konfigurasi executable host tepercaya; tidak aktif bila tidak diisi. */
  kebijakanRetensiAudit?: KebijakanRetensiAuditNAS;
  /** Dialog simpan native milik executable host; renderer tidak pernah memasok jalur tujuan. */
  pilihLokasiEksporAuditNative?: (namaSaran: string) => Promise<string | null>;
  /** Keychain/secret-store OS. Tanpa provider, arsip baru tidak boleh dibuat. Argumen ID dipakai mengambil kunci lama saat dekripsi. */
  ambilKunciEnkripsiArsipAudit?: (idKunci?: string) => Promise<KunciArsipAuditNAS>;
  /** Konfigurasi provider keychain lintas platform dari executable host tepercaya. */
  providerKunciArsipAudit?: OpsiProviderKunciLintasPlatform;
  /** Binding native lifecycle kunci dari executable host; tidak boleh berasal dari renderer. */
  penyimpananSiklusKunciArsipAudit?: OpsiNativeKeyLifecycleNAS;
  simpanCadanganKunciNative?: (namaSaran: string, isi: string) => Promise<boolean>;
  bacaCadanganKunciNative?: () => Promise<string | null>;
  /** Dialog konfirmasi native yang menampilkan ID kunci hasil dekripsi; wajib sebelum menulis kunci hasil pemulihan. */
  konfirmasiPemulihanKunciNative?: (idKunci: string) => Promise<boolean>;
  /** Simpan metadata cadangan secara atomik di penyimpanan privat host setelah berkas benar-benar tersimpan. */
  catatMetadataCadanganKunciNative?: (metadata: { terakhirDisimpanPada: string; idKunci: string; ukuranByte: number; sha256: string }) => Promise<boolean>;
  /** Konfirmasi native sebelum arsip audit ditulis kembali ke jurnal aktif. Tanpa callback, pemulihan ditolak. */
  konfirmasiPemulihanArsipAuditNative?: (detail: { nama: string; sha256: string; ukuranByte: number; terenkripsi: boolean }) => Promise<boolean>;
  /** Metadata cadangan terakhir dari host native; tidak boleh berisi jalur filesystem. */
  statusCadanganKunciNative?: () => Promise<{ tersedia: boolean; terakhirDisimpanPada?: string | null; idKunci?: string | null; ukuranByte?: number | null; sha256?: string | null }>;
  /** Memeriksa berkas cadangan aktual terhadap SHA-256 metadata privat host; tanpa callback status tidak pernah dianggap terverifikasi. */
  verifikasiCadanganKunciNative?: () => Promise<'terverifikasi' | 'hilang' | 'berubah' | 'tidak_dapat_diperiksa'>;
  /** Hanya untuk pengujian host; produksi memakai mesin paket konkret. */
  mesinUji?: MesinPaketHostNAS;
  /** Dapat dipakai host untuk melaporkan pemeriksaan direktori/ACL native. */
  periksaLingkunganNative?: () => Promise<{ direktoriTerlindungi: boolean; trustStoreTerlindungi: boolean; auditPersisten: boolean }>;
}

export interface StatusHostPaketNAS {
  tersedia: boolean;
  api: 1;
  kemampuan: {
    pemilihBerkasNative: boolean;
    otorisasiAdministrator: boolean;
    auditPersisten: boolean;
    direktoriTerlindungi: boolean;
    trustStoreTerlindungi: boolean;
    enkripsiArsipAudit: boolean;
    verifikasiDependensi: boolean;
    jurnalTransaksi: boolean;
    pemulihanOtomatis: boolean;
    isolasiPaket: boolean;
    validasiDependensiSaatCommit: boolean;
  };
  statusKunciArsipAudit: StatusKesiapanKunciNAS | 'belum_dikonfigurasi';
  alasan: string[];
}

export function buatHostPaketNAS(dependensi: DependensiHostPaketNAS) {
  const mesin = dependensi.mesinUji ?? buatMesinPaketNASHost({
    direktoriAplikasi: dependensi.direktoriAplikasi,
    lokasiTrustStore: dependensi.lokasiTrustStore,
    pilihBerkasNative: dependensi.pilihBerkasNative,
    targetHost: dependensi.targetHost,
    abiHost: dependensi.abiHost,
    batasUkuranPaketByte: dependensi.batasUkuranPaketByte,
  });

  const penyimpananAuditNative = dependensi.lokasiJurnalAudit
    ? buatPenyimpananAuditNASNode(dependensi.lokasiJurnalAudit)
    : undefined;
  const penyimpananAudit = dependensi.penyimpananAudit ?? penyimpananAuditNative;
  const jurnalAudit = penyimpananAudit ? buatPencatatAuditNAS(penyimpananAudit) : undefined;
  const penyimpananArsip = dependensi.lokasiDirektoriArsipAudit
    ? buatPenyimpananArsipAuditNASNode(dependensi.lokasiDirektoriArsipAudit)
    : undefined;
  const bolehKelolaAudit = dependensi.otorisasiKelolaAudit ?? (async () => false);
  const konfirmasiPemulihanArsipNative = dependensi.konfirmasiPemulihanArsipAuditNative ?? buatKonfirmasiPemulihanArsipAuditOS();
  const providerKunci = dependensi.providerKunciArsipAudit
    ? buatProviderKunciArsipAuditLintasPlatform(dependensi.providerKunciArsipAudit)
    : null;
  const pengelolaSiklusKunci = dependensi.penyimpananSiklusKunciArsipAudit
    ? buatPengelolaSiklusKunciNAS(buatPenyimpananSiklusKunciNASNative(dependensi.penyimpananSiklusKunciArsipAudit))
    : null;
  const ambilKunciAktif = providerKunci?.penyedia ?? dependensi.ambilKunciEnkripsiArsipAudit;
  async function periksaKesiapanKunci(): Promise<StatusKesiapanKunciNAS | 'belum_dikonfigurasi'> {
    if (providerKunci) return providerKunci.periksaKesiapan();
    if (!dependensi.ambilKunciEnkripsiArsipAudit) return 'belum_dikonfigurasi';
    let hasil: KunciArsipAuditNAS | null = null;
    try {
      hasil = await dependensi.ambilKunciEnkripsiArsipAudit();
      return hasil && typeof hasil.id === 'string' && hasil.kunci instanceof Uint8Array && hasil.kunci.byteLength === 32
        ? 'siap' : 'keychain_tidak_dapat_diakses';
    } catch { return 'keychain_tidak_dapat_diakses'; }
    finally { hasil?.kunci?.fill(0); }
  }
  async function denganKunciArsip<T>(id: string | undefined, aksi: (kunci: KunciArsipAuditNAS) => T): Promise<T> {
    if (!ambilKunciAktif) throw new Error('Provider kunci OS belum dikonfigurasi.');
    const kunci = await ambilKunciAktif(id);
    try {
      if (!kunci || typeof kunci.id !== 'string' || !(kunci.kunci instanceof Uint8Array) || kunci.kunci.byteLength !== 32) {
        throw new Error('Material kunci arsip tidak valid.');
      }
      return aksi(kunci);
    } finally { kunci?.kunci?.fill(0); }
  }
  async function dekripsiAman(isi: string, id: string): Promise<string> {
    return denganKunciArsip(id, kunci => dekripsiArsipAuditNAS(isi, kunci));
  }
  async function enkripsiAman(isi: string): Promise<string> {
    return denganKunciArsip(undefined, kunci => enkripsiArsipAuditNAS(isi, kunci));
  }
  const catatAuditNAS = jurnalAudit ? jurnalAudit.catat : dependensi.catatAuditPersisten;
  if (dependensi.lokasiJurnalPeristiwaKeamanan !== undefined &&
      (!isAbsolute(dependensi.lokasiJurnalPeristiwaKeamanan) || dependensi.lokasiJurnalPeristiwaKeamanan.trim() !== dependensi.lokasiJurnalPeristiwaKeamanan)) {
    throw new Error('Lokasi jurnal peristiwa keamanan harus berupa jalur absolut tetap dari executable host.');
  }
  const penyimpanPeristiwaKeamananNative = dependensi.lokasiJurnalPeristiwaKeamanan
    ? buatPenyimpanPeristiwaKeamananNode(dependensi.lokasiJurnalPeristiwaKeamanan)
    : undefined;
  const penyimpanPeristiwaKeamanan = dependensi.penyimpanPeristiwaKeamanan ?? penyimpanPeristiwaKeamananNative?.api;
  const pencatatPeristiwaKeamanan = penyimpanPeristiwaKeamanan
    ? buatPencatatPeristiwaKeamanan(penyimpanPeristiwaKeamanan)
    : undefined;
  const catatAudit = async (entri: Parameters<OtorisasiHostNAS['catatAudit']>[0]): Promise<void> => {
    // Audit NAS lama tetap dipertahankan; jurnal keamanan terpadu menjadi lapisan tambahan.
    await catatAuditNAS(entri);
    if (!pencatatPeristiwaKeamanan) return;
    const aksi = entri.tindakan === 'pratinjau'
      ? 'pratinjau_paket'
      : entri.tindakan === 'pasang' ? 'pasang_paket' : 'hapus_paket';
    await pencatatPeristiwaKeamanan.catat({
      domain: 'paket_nas',
      sumber: 'host_paket_nas',
      aksi,
      hasil: entri.berhasil ? 'berhasil' : 'gagal',
      waktu: entri.waktu,
      ringkasan: `Operasi ${entri.tindakan} NAS untuk ${entri.idAplikasi ?? 'paket'}: ${entri.alasan}`,
    });
  };
  async function bacaIsiArsipAudit(nama: string): Promise<{ tersimpan: string; plain: string; terenkripsi: boolean }> {
    if (!penyimpananArsip) throw new Error('Penyimpanan arsip tidak tersedia.');
    const tersimpan = await penyimpananArsip.bacaArsip(nama);
    if (!adalahArsipAuditTerenkripsi(tersimpan)) return { tersimpan, plain: tersimpan, terenkripsi: false };
    if (!ambilKunciAktif) throw new Error('Keychain arsip audit belum dikonfigurasi.');
    const envelope = JSON.parse(tersimpan) as { idKunci?: unknown };
    if (typeof envelope.idKunci !== 'string') throw new Error('ID kunci arsip tidak valid.');
    return { tersimpan, plain: await dekripsiAman(tersimpan, envelope.idKunci), terenkripsi: true };
  }
  async function bungkusArsipAudit(plain: string): Promise<string> {
    if (!ambilKunciAktif) throw new Error('Penyimpanan kunci OS belum dikonfigurasi; arsip baru ditolak agar tidak tersimpan tanpa enkripsi.');
    return enkripsiAman(plain);
  }

  const otorisasi: OtorisasiHostNAS = {
    autorisasiAdministrator: dependensi.otorisasiAdministrator,
    catatAudit,
    buatTokenAman: () => randomBytes(32).toString('base64url'),
    sekarang: () => Date.now(),
  };

  const layanan = buatLayananHostNAS({ mesin, otorisasi });

  async function bacaStatus(): Promise<StatusHostPaketNAS> {
    const alasan: string[] = [];
    const statusKunciArsipAudit = await periksaKesiapanKunci();
    const enkripsiArsipAudit = statusKunciArsipAudit === 'siap';
    if (penyimpananArsip && !enkripsiArsipAudit) alasan.push('Keychain arsip audit belum siap; pembuatan dan pemulihan arsip terenkripsi akan ditolak.');
    let lingkungan = {
      direktoriTerlindungi: false,
      trustStoreTerlindungi: false,
      auditPersisten: false,
    };
    try {
      if (dependensi.periksaLingkunganNative) {
        lingkungan = await dependensi.periksaLingkunganNative();
      } else {
        alasan.push('Host belum menyediakan pemeriksaan ACL direktori dan trust store.');
      }
    } catch {
      alasan.push('Pemeriksaan keamanan lingkungan native gagal.');
    }
    if (jurnalAudit) {
      try {
        await jurnalAudit.verifikasi();
        if (penyimpananAuditNative) {
          const pemeriksaan = await penyimpananAuditNative.periksaKeamanan();
          lingkungan.auditPersisten = pemeriksaan.aman;
          if (!pemeriksaan.aman) alasan.push(...pemeriksaan.alasan);
        }
      } catch {
        lingkungan.auditPersisten = false;
        alasan.push('Jurnal audit persisten gagal diverifikasi atau izin filesystem tidak aman.');
      }
    }
    if (!lingkungan.direktoriTerlindungi) alasan.push('Direktori aplikasi belum terbukti dilindungi oleh izin OS.');
    if (!lingkungan.trustStoreTerlindungi) alasan.push('Trust store belum terbukti dilindungi oleh izin OS.');
    if (!lingkungan.auditPersisten) alasan.push('Audit persisten belum dikonfirmasi oleh host.');
    // Implementasi host konkret belum menyediakan solver dependensi dan commit atomik
    // yang memenuhi kontrak Phase 516–518. Jangan menyiratkan kemampuan tersebut.
    alasan.push('Pemeriksaan dependensi dan commit atomik NAS belum diimplementasikan pada host ini.');
    alasan.push('Jurnal transaksi pemasangan, pemulihan otomatis, dan isolasi paket belum dibuktikan pada host ini.');
    return {
      tersedia: alasan.length === 0,
      api: 1,
      kemampuan: {
        pemilihBerkasNative: true,
        otorisasiAdministrator: true,
        auditPersisten: lingkungan.auditPersisten,
        direktoriTerlindungi: lingkungan.direktoriTerlindungi,
        trustStoreTerlindungi: lingkungan.trustStoreTerlindungi,
        enkripsiArsipAudit,
        verifikasiDependensi: false,
        jurnalTransaksi: false,
        pemulihanOtomatis: false,
        isolasiPaket: false,
        validasiDependensiSaatCommit: false,
      },
      statusKunciArsipAudit,
      alasan,
    };
  }

  return {
    versiApi: 1 as const,
    nas: {
      ...layanan,
      async statusDialogKonfirmasiArsipAudit(): Promise<unknown> {
        try { return { berhasil: true, ...(await periksaKesiapanDialogKonfirmasiArsipAuditOS()) }; }
        catch { return { berhasil: false, tersedia: false, alasan: 'Status dialog native tidak dapat diperiksa.' }; }
      },
      async statusSiklusKunciArsipAudit(): Promise<unknown> {
        if (!pengelolaSiklusKunci) return { berhasil: false, status: 'belum_dikonfigurasi', pesan: 'Binding lifecycle native keychain belum dikonfigurasi oleh executable host.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk melihat status siklus kunci.' };
          return { berhasil: true, ...(await pengelolaSiklusKunci.status()) };
        } catch { return { berhasil: false, pesan: 'Status kunci tidak dapat dibaca dari penyimpanan rahasia OS.' }; }
      },
      async buatKunciArsipAudit(): Promise<unknown> {
        if (!pengelolaSiklusKunci) return { berhasil: false, pesan: 'Binding lifecycle native keychain belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk membuat kunci arsip.' };
          const hasil = await pengelolaSiklusKunci.buatDanAktifkan();
          return { berhasil: true, id: hasil.id, pesan: 'Kunci baru dibuat dan diaktifkan di penyimpanan rahasia OS.' };
        } catch { return { berhasil: false, pesan: 'Pembuatan kunci ditolak. Kunci lama tetap dipertahankan.' }; }
      },
      async cadangkanKunciArsipAudit(input?: { id?: string; kataSandi?: string }): Promise<unknown> {
        if (!dependensi.penyimpananSiklusKunciArsipAudit || !dependensi.simpanCadanganKunciNative) return { berhasil: false, pesan: 'Penyimpanan kunci atau dialog simpan native belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk mencadangkan kunci.' };
          if (typeof input?.id !== 'string' || typeof input.kataSandi !== 'string') return { berhasil: false, pesan: 'ID dan kata sandi cadangan wajib diisi.' };
          const bundle = await buatCadanganKunciArsipNAS(buatPenyimpananSiklusKunciNASNative(dependensi.penyimpananSiklusKunciArsipAudit), input.id, input.kataSandi);
          const disimpan = await dependensi.simpanCadanganKunciNative('nusantara-nas-key-backup.json', bundle);
          if (!disimpan) return { berhasil: false, dibatalkan: true, pesan: 'Penyimpanan cadangan dibatalkan atau gagal.' };
          const metadata = { terakhirDisimpanPada: new Date().toISOString(), idKunci: input.id, ukuranByte: Buffer.byteLength(bundle, 'utf8'), sha256: createHash('sha256').update(bundle, 'utf8').digest('hex') };
          let metadataTercatat = false;
          try {
            metadataTercatat = dependensi.catatMetadataCadanganKunciNative
              ? await dependensi.catatMetadataCadanganKunciNative(metadata)
              : false;
          } catch { metadataTercatat = false; }
          return metadataTercatat
            ? { berhasil: true, metadataTercatat: true, pesan: 'Cadangan kunci terenkripsi berhasil disimpan dan metadata keberhasilannya dicatat oleh host.' }
            : { berhasil: true, metadataTercatat: false, pesan: 'Berkas cadangan berhasil disimpan, tetapi metadata belum tercatat. Konfigurasikan penyimpanan metadata native agar status dapat diverifikasi.' };
        } catch { return { berhasil: false, pesan: 'Cadangan ditolak. Kunci, kata sandi, atau izin host tidak valid.' }; }
      },
      async statusCadanganKunciArsipAudit(): Promise<unknown> {
        if (!dependensi.statusCadanganKunciNative) return { berhasil: false, tersedia: false, pesan: 'Host native belum menyediakan metadata cadangan.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, tersedia: false, pesan: 'Izin administrator diperlukan untuk melihat status cadangan.' };
          const status = await dependensi.statusCadanganKunciNative();
          if (!status || typeof status.tersedia !== 'boolean') throw new Error('Metadata cadangan tidak valid.');
          if (!status.tersedia) return { berhasil: true, tersedia: false, terakhirDisimpanPada: null, idKunci: null, ukuranByte: null, pesan: 'Belum ada cadangan kunci yang tercatat oleh host.' };
          const waktu = typeof status.terakhirDisimpanPada === 'string' ? new Date(status.terakhirDisimpanPada) : null;
          if (!waktu || !Number.isFinite(waktu.getTime()) || waktu.toISOString() !== status.terakhirDisimpanPada ||
              typeof status.idKunci !== 'string' || !/^[a-zA-Z0-9._-]{1,80}$/.test(status.idKunci) ||
              !Number.isSafeInteger(status.ukuranByte) || (status.ukuranByte as number) < 1 || (status.ukuranByte as number) > 16 * 1024 ||
              (status.sha256 !== undefined && status.sha256 !== null && (typeof status.sha256 !== 'string' || !/^[a-f0-9]{64}$/.test(status.sha256)))) {
            throw new Error('Metadata cadangan tidak lolos validasi.');
          }
          let integritas: 'terverifikasi' | 'hilang' | 'berubah' | 'tidak_dapat_diperiksa' = 'tidak_dapat_diperiksa';
          if (typeof status.sha256 === 'string' && dependensi.verifikasiCadanganKunciNative) {
            try { integritas = await dependensi.verifikasiCadanganKunciNative(); } catch { integritas = 'tidak_dapat_diperiksa'; }
          }
          if (!['terverifikasi', 'hilang', 'berubah', 'tidak_dapat_diperiksa'].includes(integritas)) integritas = 'tidak_dapat_diperiksa';
          return { berhasil: true, tersedia: true, terakhirDisimpanPada: waktu.toISOString(), idKunci: status.idKunci,
            ukuranByte: status.ukuranByte, integritas, pesan: integritas === 'terverifikasi' ? 'Berkas cadangan cocok dengan sidik SHA-256 yang disimpan host.' :
              integritas === 'hilang' ? 'Berkas cadangan tidak ditemukan.' : integritas === 'berubah' ? 'Berkas cadangan berubah dan tidak cocok dengan metadata.' : 'Integritas belum dapat diperiksa; host native belum menyediakan verifikasi berkas.' };
        } catch { return { berhasil: false, tersedia: false, pesan: 'Status cadangan tidak dapat diverifikasi oleh host native.' }; }
      },
      async pulihkanCadanganKunciArsipAudit(input?: { kataSandi?: string }): Promise<unknown> {
        if (!dependensi.penyimpananSiklusKunciArsipAudit || !dependensi.bacaCadanganKunciNative || !dependensi.konfirmasiPemulihanKunciNative) return { berhasil: false, pesan: 'Penyimpanan kunci, dialog buka, atau konfirmasi pemulihan native belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk memulihkan kunci.' };
          if (typeof input?.kataSandi !== 'string') return { berhasil: false, pesan: 'Kata sandi pemulihan wajib diisi.' };
          const bundle = await dependensi.bacaCadanganKunciNative();
          if (bundle === null) return { berhasil: false, dibatalkan: true, pesan: 'Pemulihan dibatalkan.' };
          if (typeof bundle !== 'string' || Buffer.byteLength(bundle, 'utf8') > 16 * 1024) return { berhasil: false, pesan: 'Berkas cadangan tidak valid atau terlalu besar.' };
          const hasil = await pulihkanCadanganKunciArsipNAS(
            buatPenyimpananSiklusKunciNASNative(dependensi.penyimpananSiklusKunciArsipAudit), bundle, input.kataSandi,
            id => dependensi.konfirmasiPemulihanKunciNative!(id),
          );
          return { berhasil: true, id: hasil.id, aktif: false, pesan: 'Kunci berhasil dipulihkan sebagai kunci nonaktif. Aktifkan secara terpisah setelah pemeriksaan.' };
        } catch (error) {
          if (error instanceof PemulihanKunciDibatalkanError) return { berhasil: false, dibatalkan: true, pesan: 'Pemulihan dibatalkan. Tidak ada kunci yang disimpan atau diaktifkan.' };
          return { berhasil: false, pesan: 'Pemulihan gagal. Kata sandi salah, cadangan rusak, konfirmasi native gagal, atau ID kunci sudah ada.' };
        }
      },
      async aktifkanKunciArsipAudit(input?: { id?: string }): Promise<unknown> {
        if (!pengelolaSiklusKunci) return { berhasil: false, pesan: 'Binding lifecycle native keychain belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk mengganti kunci aktif.' };
          if (typeof input?.id !== 'string') return { berhasil: false, pesan: 'ID kunci arsip wajib diisi.' };
          const hasil = await pengelolaSiklusKunci.aktifkanKunciTersimpan(input.id);
          return { berhasil: true, id: hasil.id, pesan: 'Kunci tersimpan berhasil diaktifkan kembali.' };
        } catch { return { berhasil: false, pesan: 'Kunci tidak ditemukan atau tidak lolos validasi; kunci aktif tidak diubah.' }; }
      },
      async eksporArsipAudit(input?: { nama?: string }): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit || !dependensi.pilihLokasiEksporAuditNative) {
          return { berhasil: false, pesan: 'Penyimpanan arsip atau dialog ekspor native belum dikonfigurasi.' };
        }
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk mengekspor arsip audit.' };
          if (typeof input?.nama !== 'string' || !/^audit-[a-f0-9]{24}\.nas-archive\.json$/.test(input.nama)) {
            return { berhasil: false, pesan: 'Nama arsip tidak valid.' };
          }
          const isi = await bacaIsiArsipAudit(input.nama);
          const data = verifikasiArsipJurnalAuditNAS(isi.plain, 8 * 1024 * 1024, 50_000);
          await jurnalAudit.verifikasiIsi(data.isi);
          const tujuan = await dependensi.pilihLokasiEksporAuditNative(input.nama);
          if (tujuan === null) return { berhasil: false, dibatalkan: true, pesan: 'Ekspor dibatalkan oleh pengguna.' };
          if (typeof tujuan !== 'string' || tujuan.length > 2048) throw new Error('Jalur tujuan native tidak valid.');
          const hasil = await penyimpananArsip.eksporArsipKeJalur(input.nama, tujuan, isi.tersimpan);
          const salinan = await import('node:fs/promises').then(fs => fs.readFile(hasil.jalur, 'utf8'));
          const plainSalinan = isi.terenkripsi ? await dekripsiAman(salinan, (JSON.parse(salinan) as { idKunci: string }).idKunci) : salinan;
          const hasilVerifikasi = verifikasiArsipJurnalAuditNAS(plainSalinan, 8 * 1024 * 1024, 50_000);
          if (hasilVerifikasi.sha256 !== data.sha256 || salinan !== isi.tersimpan) throw new Error('Verifikasi salinan ekspor gagal.');
          return { berhasil: true, nama: input.nama, ukuranByte: hasil.ukuranByte, sha256: data.sha256,
            pesan: 'Salinan arsip berhasil diekspor dan diverifikasi ulang.' };
        } catch {
          return { berhasil: false, pesan: 'Ekspor ditolak. Arsip, izin, atau lokasi tujuan tidak lolos pemeriksaan keamanan.' };
        }
      },
      async buatRencanaPemulihanArsipAudit(input?: { nama?: string }): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit) return { berhasil: false, pesan: 'Penyimpanan arsip audit belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk membuat rencana pemulihan.' };
          if (typeof input?.nama !== 'string') return { berhasil: false, pesan: 'Nama arsip wajib dipilih.' };
          const tersimpan = await penyimpananArsip.bacaArsip(input.nama);
          const terenkripsi = adalahArsipAuditTerenkripsi(tersimpan);
          const plain = terenkripsi
            ? await dekripsiAman(tersimpan, (JSON.parse(tersimpan) as { idKunci: string }).idKunci)
            : tersimpan;
          const data = verifikasiArsipJurnalAuditNAS(plain, 8 * 1024 * 1024, 50_000);
          await jurnalAudit.verifikasiIsi(data.isi);
          const rencana = buatRencanaPemulihanArsipNAS(input.nama, tersimpan);
          return { berhasil: true, rencana, terenkripsi, pesan: 'Rencana dibuat. Pemulihan tetap memerlukan pemeriksaan ulang dan persetujuan native.' };
        } catch {
          return { berhasil: false, pesan: 'Rencana ditolak. Arsip, kunci, atau integritas tidak lolos pemeriksaan.' };
        }
      },
      async diagnosisPemulihanArsipAudit(): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit) return { berhasil: false, pesan: 'Penyimpanan arsip audit belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk mendiagnosis pemulihan arsip.' };
          const daftar = await penyimpananArsip.daftarArsip();
          const hasil = await diagnosisPemulihanArsipNAS(daftar, {
            baca: nama => penyimpananArsip!.bacaArsip(nama),
            periksaKunci: async id => {
              try { await denganKunciArsip(id, () => true); return true; } catch { return false; }
            },
            verifikasi: async (tersimpan, terenkripsi) => {
              let plain = tersimpan;
              if (terenkripsi) {
                const amplop = JSON.parse(tersimpan) as { idKunci: string };
                plain = await dekripsiAman(tersimpan, amplop.idKunci);
              }
              const data = verifikasiArsipJurnalAuditNAS(plain, 8 * 1024 * 1024, 50_000);
              await jurnalAudit!.verifikasiIsi(data.isi);
            },
          });
          return {
            berhasil: true,
            jumlahArsip: hasil.length,
            jumlahSiapDipulihkan: hasil.filter(item => item.status === 'siap_dipulihkan').length,
            jumlahKunciTidakTersedia: hasil.filter(item => item.status === 'kunci_tidak_tersedia').length,
            jumlahIntegritasGagal: hasil.filter(item => item.status === 'integritas_gagal').length,
            jumlahTidakDapatDiperiksa: hasil.filter(item => item.status === 'tidak_dapat_diperiksa').length,
            arsip: hasil,
            pesan: 'Diagnosis selesai tanpa mengubah arsip, jurnal, atau kunci aktif.',
          };
        } catch {
          return { berhasil: false, pesan: 'Diagnosis ditolak atau gagal. Tidak ada arsip maupun kunci yang diubah.' };
        }
      },
      async periksaKompatibilitasArsipAudit(): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit) return { berhasil: false, pesan: 'Penyimpanan arsip audit belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk memeriksa kompatibilitas arsip.' };
          const daftar = await penyimpananArsip.daftarArsip();
          if (daftar.length > 200) return { berhasil: false, pesan: 'Jumlah arsip melebihi batas pemeriksaan aman (200).' };
          const gagal: Array<{ nama: string; alasan: string }> = [];
          let terverifikasi = 0;
          for (const item of daftar) {
            try {
              const isi = await bacaIsiArsipAudit(item.nama);
              const data = verifikasiArsipJurnalAuditNAS(isi.plain, 8 * 1024 * 1024, 50_000);
              await jurnalAudit.verifikasiIsi(data.isi);
              terverifikasi += 1;
            } catch {
              gagal.push({ nama: item.nama, alasan: 'Kunci arsip tidak tersedia atau integritas arsip gagal diverifikasi.' });
            }
          }
          return { berhasil: true, kompatibel: gagal.length === 0, jumlahArsip: daftar.length,
            jumlahTerverifikasi: terverifikasi, jumlahGagal: gagal.length, gagal,
            pesan: gagal.length === 0 ? 'Semua arsip dapat dibuka dan lolos pemeriksaan integritas.' : 'Sebagian arsip tidak dapat dibuka atau gagal diverifikasi. Kunci aktif tidak diubah.' };
        } catch { return { berhasil: false, pesan: 'Pemeriksaan kompatibilitas dibatalkan; tidak ada kunci atau arsip yang diubah.' }; }
      },
      async daftarArsipAudit(): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit) return { berhasil: false, pesan: 'Penyimpanan arsip audit belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk melihat arsip audit.' };
          const daftar = await penyimpananArsip.daftarArsip();
          const arsip = [];
          for (const item of daftar) {
            const isi = await bacaIsiArsipAudit(item.nama);
            const data = verifikasiArsipJurnalAuditNAS(isi.plain, 8 * 1024 * 1024, 50_000);
            await jurnalAudit.verifikasiIsi(data.isi);
            arsip.push({ nama: item.nama, ukuranByte: item.ukuranByte, dibuatPada: data.dibuatPada, jumlahEntri: data.jumlahEntri, sha256: data.sha256, terenkripsi: isi.terenkripsi });
          }
          return { berhasil: true, arsip };
        } catch { return { berhasil: false, pesan: 'Daftar arsip tidak dapat dibaca atau integritas salah satu arsip gagal.' }; }
      },
      async statusRetensiAudit(): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit) return { berhasil: false, pesan: 'Penyimpanan arsip audit belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk melihat kuota arsip.' };
          const daftar = await penyimpananArsip.daftarArsip();
          let totalByte = 0;
          for (const item of daftar) {
            const isi = await bacaIsiArsipAudit(item.nama);
            const data = verifikasiArsipJurnalAuditNAS(isi.plain, 8 * 1024 * 1024, 50_000);
            await jurnalAudit.verifikasiIsi(data.isi);
            totalByte += item.ukuranByte;
          }
          const kebijakan = dependensi.kebijakanRetensiAudit;
          return { berhasil: true, aktif: Boolean(kebijakan), jumlahArsip: daftar.length, totalByte,
            maksJumlahArsip: kebijakan?.maksJumlahArsip ?? null, maksTotalByte: kebijakan?.maksTotalByte ?? null,
            pesan: kebijakan ? 'Kuota retensi diverifikasi oleh host.' : 'Retensi belum dikonfigurasi; tidak ada arsip yang akan dihapus.' };
        } catch { return { berhasil: false, pesan: 'Status kuota gagal diverifikasi; tidak ada penghapusan yang diizinkan.' }; }
      },
      async terapkanRetensiAudit(): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit) return { berhasil: false, pesan: 'Penyimpanan arsip audit belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk menerapkan retensi.' };
          const kebijakan = dependensi.kebijakanRetensiAudit;
          if (!kebijakan) return { berhasil: false, pesan: 'Kebijakan retensi belum dikonfigurasi oleh executable host.' };
          const daftar = await penyimpananArsip.daftarArsip();
          const terverifikasi = [];
          for (const item of daftar) {
            const isi = await bacaIsiArsipAudit(item.nama);
            const data = verifikasiArsipJurnalAuditNAS(isi.plain, 8 * 1024 * 1024, 50_000);
            await jurnalAudit.verifikasiIsi(data.isi);
            terverifikasi.push({ nama: item.nama, ukuranByte: item.ukuranByte, dibuatPada: data.dibuatPada });
          }
          const rencana = rencanakanRetensiAuditNAS(terverifikasi, kebijakan);
          for (const nama of rencana.hapus) await penyimpananArsip.hapusArsip(nama);
          return { berhasil: true, dihapus: rencana.hapus.length, ...rencana,
            pesan: rencana.hapus.length ? 'Arsip tertua yang melewati kuota berhasil dipangkas.' : 'Kuota arsip masih terpenuhi; tidak ada arsip dihapus.' };
        } catch { return { berhasil: false, pesan: 'Retensi dibatalkan. Integritas, izin, atau batas kuota tidak aman; arsip tidak dipangkas.' }; }
      },
      async rotasiAudit(): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit || !penyimpananAudit) return { berhasil: false, pesan: 'Penyimpanan jurnal dan arsip native belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk merotasi jurnal audit.' };
          return await jurnalAudit.denganJurnalTerverifikasi(async isi => {
            const hasil = await rotasiJurnalAuditNAS({
              isiJurnal: isi, verifikasiJurnal: jurnalAudit.verifikasiIsi,
              simpanArsipAtomik: async (nama, plain) => {
                const tersimpan = await bungkusArsipAudit(plain);
                const hasil = await penyimpananArsip.simpanArsipAtomik(nama, tersimpan);
                const hasilPlain = await dekripsiAman(hasil, (JSON.parse(hasil) as { idKunci: string }).idKunci);
                if (hasilPlain !== plain) throw new Error('Verifikasi arsip terenkripsi tidak cocok.');
                return hasilPlain;
              },
              kosongkanJurnalAtomik: () => penyimpananArsip.kosongkanJurnalAtomik(penyimpananAudit.jalurBerkas),
            });
            return { berhasil: true, ...hasil, pesan: hasil.diputar ? 'Jurnal berhasil diarsipkan.' : 'Jurnal kosong; tidak ada yang perlu diarsipkan.' };
          });
        } catch { return { berhasil: false, pesan: 'Rotasi gagal. Jurnal aktif dipertahankan; periksa izin dan ruang penyimpanan.' }; }
      },
      async pulihkanArsipAudit(input?: { nama?: string; sha256?: string; ukuranByte?: number }): Promise<unknown> {
        if (!penyimpananArsip || !jurnalAudit || !penyimpananAudit) return { berhasil: false, pesan: 'Penyimpanan jurnal dan arsip native belum dikonfigurasi.' };
        try {
          if (!await bolehKelolaAudit()) return { berhasil: false, pesan: 'Izin administrator diperlukan untuk memulihkan arsip audit.' };
          if (typeof input?.nama !== 'string' || !/^audit-[a-f0-9]{24}\.nas-archive\.json$/.test(input.nama)) return { berhasil: false, pesan: 'Nama arsip tidak valid.' };
          if (typeof input.sha256 !== 'string' || typeof input.ukuranByte !== 'number' || !Number.isSafeInteger(input.ukuranByte)) {
            return { berhasil: false, pesan: 'Rencana pemulihan yang terikat hash dan ukuran arsip wajib disertakan.' };
          }
          const namaArsip = input.nama;
          const hashRencana = input.sha256;
          const ukuranRencana = input.ukuranByte;
          if (typeof hashRencana !== 'string' || typeof ukuranRencana !== 'number') return { berhasil: false, pesan: 'Hash atau ukuran rencana tidak valid.' };
          const tersimpan = await penyimpananArsip.bacaArsip(namaArsip);
          const rencana = { nama: namaArsip, sha256: hashRencana, ukuranByte: ukuranRencana };
          if (!cocokkanArsipDenganRencanaNAS(rencana, tersimpan)) {
            return { berhasil: false, pesan: 'Arsip berubah sejak rencana dibuat. Buat rencana baru sebelum mencoba lagi.' };
          }
          const isiArsip = await bacaIsiArsipAudit(input.nama);
          const arsip = verifikasiArsipJurnalAuditNAS(isiArsip.plain, 8 * 1024 * 1024, 50_000);
          await jurnalAudit.verifikasiIsi(arsip.isi);
          return await jurnalAudit.denganJurnalTerverifikasi(async isiAktif => {
            if (isiAktif.length !== 0) throw new Error('Jurnal aktif tidak kosong.');
            if (!dependensi.konfirmasiPemulihanArsipAuditNative) throw new Error('Dialog konfirmasi native belum dikonfigurasi.');
            const disetujui = await dependensi.konfirmasiPemulihanArsipAuditNative({
              nama: namaArsip, sha256: hashRencana, ukuranByte: ukuranRencana,
              terenkripsi: isiArsip.terenkripsi,
            });
            if (!disetujui) return { berhasil: false, dibatalkan: true, pesan: 'Pemulihan dibatalkan. Jurnal aktif dan arsip sumber tidak diubah.' };
            const terbaru = await penyimpananArsip.bacaArsip(namaArsip);
            if (!cocokkanArsipDenganRencanaNAS(rencana, terbaru)) throw new Error('Arsip berubah setelah konfirmasi.');
            await penyimpananArsip.pulihkanJurnalAtomik(penyimpananAudit.jalurBerkas, arsip.isi);
            await jurnalAudit.verifikasi();
            return { berhasil: true, pesan: 'Jurnal audit berhasil dipulihkan setelah verifikasi hash dan persetujuan native.' };
          });
        } catch { return { berhasil: false, pesan: 'Pemulihan ditolak. Jurnal aktif harus kosong dan arsip harus utuh.' }; }
      },
      async riwayatAudit(input?: { terakhir?: number }): Promise<unknown> {
        const terakhir = input?.terakhir ?? 100;
        if (!Number.isSafeInteger(terakhir) || terakhir < 1 || terakhir > 200) {
          return { berhasil: false, pesan: 'Jumlah riwayat audit tidak valid.' };
        }
        if (!jurnalAudit || !dependensi.otorisasiBacaAudit) {
          return { berhasil: false, pesan: 'Riwayat audit belum tersedia pada host.' };
        }
        try {
          if (!await dependensi.otorisasiBacaAudit()) {
            return { berhasil: false, pesan: 'Izin administrator diperlukan untuk membaca riwayat audit.' };
          }
          const hasil = await jurnalAudit.baca(terakhir);
          return { berhasil: true, entri: hasil };
        } catch {
          return { berhasil: false, pesan: 'Riwayat audit tidak dapat dibaca atau gagal diverifikasi.' };
        }
      },
    },
    status: bacaStatus,
  };
}
