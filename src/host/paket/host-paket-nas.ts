/**
 * Fase 342 — komposisi host native untuk layanan paket NAS.
 *
 * Modul ini menjadi titik sambung tunggal proses host. Seluruh kemampuan OS
 * (dialog berkas, otorisasi administrator, dan audit persisten) wajib diinjeksi
 * oleh executable host; renderer tidak dapat memasok implementasi tersebut.
 */
import { randomBytes } from 'node:crypto';
import { buatPencatatAuditNAS, type OpsiPencatatAuditNAS } from './audit-paket-nas';
import { buatPenyimpananAuditNASNode } from './audit-paket-nas-node';
import {
  buatLayananHostNAS,
  type MesinPaketHostNAS,
  type OtorisasiHostNAS,
} from '../../paket/nas-host-service';
import { buatMesinPaketNASHost, type OpsiMesinPaketNASHost } from '../../paket/nas-host-runtime';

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
  };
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
  const catatAudit = jurnalAudit ? jurnalAudit.catat : dependensi.catatAuditPersisten;

  const otorisasi: OtorisasiHostNAS = {
    autorisasiAdministrator: dependensi.otorisasiAdministrator,
    catatAudit,
    buatTokenAman: () => randomBytes(32).toString('base64url'),
    sekarang: () => Date.now(),
  };

  const layanan = buatLayananHostNAS({ mesin, otorisasi });

  async function bacaStatus(): Promise<StatusHostPaketNAS> {
    const alasan: string[] = [];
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
    return {
      tersedia: alasan.length === 0,
      api: 1,
      kemampuan: {
        pemilihBerkasNative: true,
        otorisasiAdministrator: true,
        auditPersisten: lingkungan.auditPersisten,
        direktoriTerlindungi: lingkungan.direktoriTerlindungi,
        trustStoreTerlindungi: lingkungan.trustStoreTerlindungi,
      },
      alasan,
    };
  }

  return {
    versiApi: 1 as const,
    nas: {
      ...layanan,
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
