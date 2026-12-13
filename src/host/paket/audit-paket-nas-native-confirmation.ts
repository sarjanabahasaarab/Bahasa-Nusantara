/**
 * Fase 371 — kontrak aman untuk dialog konfirmasi pemulihan arsip audit.
 *
 * Implementasi dialog wajib disediakan executable host (main process), bukan
 * renderer. Adapter ini hanya membentuk payload terverifikasi dan menolak
 * secara default jika input tidak valid, dialog gagal, atau pengguna batal.
 */
export interface DetailKonfirmasiPemulihanArsipNAS {
  nama: string;
  sha256: string;
  ukuranByte: number;
  terenkripsi: boolean;
}
export interface PermintaanDialogKonfirmasiNativeNAS {
  judul: string;
  pesan: string;
  rincian: readonly { label: string; nilai: string }[];
  labelSetuju: string;
  labelBatal: string;
  tindakanBerisiko: true;
}
export type TampilkanDialogKonfirmasiNativeNAS =
  (permintaan: PermintaanDialogKonfirmasiNativeNAS) => Promise<boolean>;

const NAMA_VALID = /^audit-[a-f0-9]{24}\.nas-archive\.json$/;
const HASH_VALID = /^[a-f0-9]{64}$/;

export function validasiDetailKonfirmasiPemulihanArsipNAS(
  detail: DetailKonfirmasiPemulihanArsipNAS,
): boolean {
  return !!detail &&
    typeof detail.nama === 'string' && NAMA_VALID.test(detail.nama) &&
    typeof detail.sha256 === 'string' && HASH_VALID.test(detail.sha256) &&
    Number.isSafeInteger(detail.ukuranByte) && detail.ukuranByte > 0 &&
    typeof detail.terenkripsi === 'boolean';
}

/**
 * Menghasilkan callback untuk DependensiHostPaketNAS.
 * Fungsi tampilkanDialog harus terikat pada dialog modal native milik host.
 */
export function buatKonfirmasiPemulihanArsipAuditNative(
  tampilkanDialog: TampilkanDialogKonfirmasiNativeNAS,
): (detail: DetailKonfirmasiPemulihanArsipNAS) => Promise<boolean> {
  if (typeof tampilkanDialog !== 'function') {
    throw new TypeError('Binding dialog konfirmasi native wajib disediakan.');
  }
  return async (detail) => {
    if (!validasiDetailKonfirmasiPemulihanArsipNAS(detail)) return false;
    const permintaan: PermintaanDialogKonfirmasiNativeNAS = {
      judul: 'Konfirmasi pemulihan arsip audit',
      pesan: 'Arsip akan ditulis ke jurnal audit aktif. Pastikan rincian arsip sesuai.',
      rincian: [
        { label: 'Nama arsip', nilai: detail.nama },
        { label: 'SHA-256', nilai: detail.sha256 },
        { label: 'Ukuran (byte)', nilai: String(detail.ukuranByte) },
        { label: 'Enkripsi', nilai: detail.terenkripsi ? 'Ya' : 'Tidak' },
      ],
      labelSetuju: 'Pulihkan arsip',
      labelBatal: 'Batal',
      tindakanBerisiko: true,
    };
    try {
      return (await tampilkanDialog(permintaan)) === true;
    } catch {
      return false;
    }
  };
}
