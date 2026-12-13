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
export interface ArsipRiwayatAuditNAS { nama: string; ukuranByte: number; dibuatPada: string; jumlahEntri: number; sha256: string; }
interface JembatanAuditNAS {
  riwayatAudit(input?: { terakhir?: number }): Promise<unknown>;
  daftarArsipAudit?(): Promise<unknown>;
  rotasiAudit?(): Promise<unknown>;
  pulihkanArsipAudit?(input: { nama: string }): Promise<unknown>;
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

export async function daftarArsipAuditNAS(): Promise<{ tersedia: boolean; arsip: ArsipRiwayatAuditNAS[]; pesan: string }> {
  const host = layanan();
  if (!host?.daftarArsipAudit) return { tersedia: false, arsip: [], pesan: 'Host belum menyediakan pengelolaan arsip audit.' };
  try {
    const raw = await host.daftarArsipAudit();
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) throw new Error();
    const data = raw as Record<string, unknown>;
    if (data.berhasil !== true || !Array.isArray(data.arsip) || data.arsip.length > 200) return { tersedia: false, arsip: [], pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : 'Arsip audit belum tersedia.' };
    const arsip: ArsipRiwayatAuditNAS[] = [];
    for (const item of data.arsip) {
      if (!item || typeof item !== 'object' || Array.isArray(item)) throw new Error();
      const e = item as Record<string, unknown>;
      if (typeof e.nama !== 'string' || !/^audit-[a-f0-9]{24}\.nas-archive\.json$/.test(e.nama) || !Number.isSafeInteger(e.ukuranByte) || (e.ukuranByte as number) < 0 || typeof e.dibuatPada !== 'string' || !Number.isFinite(Date.parse(e.dibuatPada)) || !Number.isSafeInteger(e.jumlahEntri) || (e.jumlahEntri as number) < 0 || typeof e.sha256 !== 'string' || !/^[a-f0-9]{64}$/.test(e.sha256)) throw new Error();
      arsip.push({ nama: e.nama, ukuranByte: e.ukuranByte as number, dibuatPada: new Date(e.dibuatPada).toISOString(), jumlahEntri: e.jumlahEntri as number, sha256: e.sha256 });
    }
    return { tersedia: true, arsip, pesan: 'Arsip audit telah diverifikasi host.' };
  } catch { return { tersedia: false, arsip: [], pesan: 'Respons arsip audit tidak valid atau gagal diverifikasi.' }; }
}

export async function rotasiAuditNAS(): Promise<{ berhasil: boolean; pesan: string }> {
  const host = layanan();
  if (!host?.rotasiAudit) return { berhasil: false, pesan: 'Host belum menyediakan rotasi jurnal audit.' };
  try { const raw = await host.rotasiAudit(); if (!raw || typeof raw !== 'object' || Array.isArray(raw)) throw new Error(); const data = raw as Record<string, unknown>; return { berhasil: data.berhasil === true, pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : data.berhasil === true ? 'Rotasi jurnal berhasil.' : 'Rotasi jurnal ditolak host.' }; }
  catch { return { berhasil: false, pesan: 'Host gagal menjalankan rotasi jurnal audit.' }; }
}

export async function pulihkanArsipAuditNAS(nama: string): Promise<{ berhasil: boolean; pesan: string }> {
  const host = layanan();
  if (!host?.pulihkanArsipAudit) return { berhasil: false, pesan: 'Host belum menyediakan pemulihan arsip audit.' };
  if (!/^audit-[a-f0-9]{24}\.nas-archive\.json$/.test(nama)) return { berhasil: false, pesan: 'Nama arsip tidak valid.' };
  try { const raw = await host.pulihkanArsipAudit({ nama }); if (!raw || typeof raw !== 'object' || Array.isArray(raw)) throw new Error(); const data = raw as Record<string, unknown>; return { berhasil: data.berhasil === true, pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : data.berhasil === true ? 'Arsip berhasil dipulihkan.' : 'Pemulihan ditolak host.' }; }
  catch { return { berhasil: false, pesan: 'Host gagal memulihkan arsip audit.' }; }
}