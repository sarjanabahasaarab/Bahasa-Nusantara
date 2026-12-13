/**
 * Fase 344 — adapter baca-saja untuk riwayat audit paket NAS.
 * Renderer hanya menerima rekaman yang sudah diverifikasi oleh proses host.
 */
export type TindakanAuditNAS = 'pratinjau' | 'pasang' | 'hapus';
export interface EntriRiwayatAuditNAS {
  tindakan: TindakanAuditNAS;
  idAplikasi?: string;
  berhasil: boolean;
  alasan: string;
  waktu: string;
}
export interface HasilRiwayatAuditNAS {
  tersedia: boolean;
  entri: EntriRiwayatAuditNAS[];
  pesan: string;
}
interface JembatanAuditNAS {
  riwayatAudit(input?: { terakhir?: number }): Promise<unknown>;
}
const ID_VALID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;
const TINDAKAN = new Set<TindakanAuditNAS>(['pratinjau', 'pasang', 'hapus']);

function layanan(): JembatanAuditNAS | undefined {
  if (typeof window === 'undefined') return undefined;
  const host = (window as unknown as { nusantaraNative?: { versiApi?: number; nas?: JembatanAuditNAS } }).nusantaraNative;
  if (host?.versiApi !== 1 || !host.nas || typeof host.nas.riwayatAudit !== 'function') return undefined;
  return host.nas;
}

export async function bacaRiwayatAuditNAS(terakhir = 100): Promise<HasilRiwayatAuditNAS> {
  if (!Number.isSafeInteger(terakhir) || terakhir < 1 || terakhir > 200) {
    return { tersedia: false, entri: [], pesan: 'Jumlah riwayat yang diminta tidak valid.' };
  }
  const host = layanan();
  if (!host) return { tersedia: false, entri: [], pesan: 'Host belum menyediakan layanan riwayat audit NAS.' };
  try {
    const respons = await host.riwayatAudit({ terakhir });
    if (!respons || typeof respons !== 'object' || Array.isArray(respons)) {
      return { tersedia: false, entri: [], pesan: 'Respons riwayat audit dari host tidak valid.' };
    }
    const data = respons as Record<string, unknown>;
    if (data.berhasil !== true || !Array.isArray(data.entri) || data.entri.length > terakhir) {
      return {
        tersedia: false, entri: [],
        pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : 'Riwayat audit tidak tersedia atau gagal diverifikasi.',
      };
    }
    const entri: EntriRiwayatAuditNAS[] = [];
    for (const item of data.entri) {
      if (!item || typeof item !== 'object' || Array.isArray(item)) {
        return { tersedia: false, entri: [], pesan: 'Rekaman audit tidak memenuhi kontrak keamanan.' };
      }
      const e = item as Record<string, unknown>;
      if (typeof e.tindakan !== 'string' || !TINDAKAN.has(e.tindakan as TindakanAuditNAS) ||
          typeof e.berhasil !== 'boolean' || typeof e.alasan !== 'string' || e.alasan.length > 240 ||
          typeof e.waktu !== 'string' || !Number.isFinite(Date.parse(e.waktu)) ||
          (e.idAplikasi !== undefined && (typeof e.idAplikasi !== 'string' || !ID_VALID.test(e.idAplikasi)))) {
        return { tersedia: false, entri: [], pesan: 'Rekaman audit tidak memenuhi kontrak keamanan.' };
      }
      entri.push({
        tindakan: e.tindakan as TindakanAuditNAS,
        ...(typeof e.idAplikasi === 'string' ? { idAplikasi: e.idAplikasi } : {}),
        berhasil: e.berhasil,
        alasan: e.alasan,
        waktu: new Date(e.waktu).toISOString(),
      });
    }
    return { tersedia: true, entri: entri.reverse(), pesan: 'Riwayat audit diverifikasi oleh host.' };
  } catch {
    return { tersedia: false, entri: [], pesan: 'Host gagal membaca riwayat audit. Tidak ada data yang ditampilkan.' };
  }
}
