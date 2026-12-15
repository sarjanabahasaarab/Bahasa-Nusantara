/**
 * Fase 428 — cakupan sumber audit keamanan yang benar-benar tersedia.
 * Ketersediaan API bukan bukti bahwa semua operasi domain telah dicatat.
 */
export type StatusSumberAudit = 'api_tersedia' | 'belum_tersedia';
export interface SumberCakupanAudit {
  id: 'paket_nas' | 'jaringan_dns' | 'firewall' | 'driver' | 'layanan_sistem';
  nama: string;
  status: StatusSumberAudit;
  keterangan: string;
}
interface HostAudit {
  versiApi?: number;
  nas?: { riwayatAudit?: unknown };
}
export function bacaCakupanAuditKeamanan(host?: HostAudit | null): SumberCakupanAudit[] {
  let native = host;
  if (host === undefined) {
    native = typeof window !== 'undefined'
      ? (window as Window & { nusantaraNative?: HostAudit }).nusantaraNative
      : undefined;
  }
  const paketTersedia = native?.versiApi === 1 &&
    typeof native.nas?.riwayatAudit === 'function';
  return [
    {
      id: 'paket_nas', nama: 'Operasi paket NAS',
      status: paketTersedia ? 'api_tersedia' : 'belum_tersedia',
      keterangan: paketTersedia
        ? 'API riwayat paket NAS terdaftar; setiap pembacaan tetap harus lolos validasi host.'
        : 'API riwayat paket NAS belum tersedia pada host ini.',
    },
    { id: 'jaringan_dns', nama: 'Jaringan dan DNS', status: 'belum_tersedia',
      keterangan: 'Belum ada penyedia peristiwa audit jaringan/DNS yang terhubung ke kontrak ini.' },
    { id: 'firewall', nama: 'Firewall', status: 'belum_tersedia',
      keterangan: 'Belum ada penyedia peristiwa audit firewall yang terhubung ke kontrak ini.' },
    { id: 'driver', nama: 'Driver perangkat', status: 'belum_tersedia',
      keterangan: 'Belum ada penyedia peristiwa audit perubahan driver yang terhubung ke kontrak ini.' },
    { id: 'layanan_sistem', nama: 'Layanan sistem', status: 'belum_tersedia',
      keterangan: 'Belum ada penyedia peristiwa audit layanan sistem yang terhubung ke kontrak ini.' },
  ];
}
