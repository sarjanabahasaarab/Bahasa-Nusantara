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
export interface ArsipRiwayatAuditNAS { nama: string; ukuranByte: number; dibuatPada: string; jumlahEntri: number; sha256: string; terenkripsi?: boolean; }
interface JembatanAuditNAS {
  statusDialogKonfirmasiArsipAudit?(): Promise<unknown>;
  riwayatAudit(input?: { terakhir?: number }): Promise<unknown>;
  daftarArsipAudit?(): Promise<unknown>;
  rotasiAudit?(): Promise<unknown>;
  buatRencanaPemulihanArsipAudit?(input: { nama: string }): Promise<unknown>;
  pulihkanArsipAudit?(input: { nama: string; sha256: string; ukuranByte: number }): Promise<unknown>;
  eksporArsipAudit?(input: { nama: string }): Promise<unknown>;
  statusRetensiAudit?(): Promise<unknown>;
  terapkanRetensiAudit?(): Promise<unknown>;
  statusSiklusKunciArsipAudit?(): Promise<unknown>;
  buatKunciArsipAudit?(): Promise<unknown>;
  aktifkanKunciArsipAudit?(input: { id: string }): Promise<unknown>;
  periksaKompatibilitasArsipAudit?(): Promise<unknown>;
  cadangkanKunciArsipAudit?(input: { id: string; kataSandi: string }): Promise<unknown>;
  pulihkanCadanganKunciArsipAudit?(input: { kataSandi: string }): Promise<unknown>;
  statusCadanganKunciArsipAudit?(): Promise<unknown>;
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
      if (e.terenkripsi !== undefined && typeof e.terenkripsi !== 'boolean') throw new Error();
      arsip.push({ nama: e.nama, ukuranByte: e.ukuranByte as number, dibuatPada: new Date(e.dibuatPada).toISOString(), jumlahEntri: e.jumlahEntri as number, sha256: e.sha256, terenkripsi: e.terenkripsi === true });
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

export async function pulihkanArsipAuditNAS(nama: string): Promise<{ berhasil: boolean; dibatalkan?: boolean; pesan: string }> {
  const host = layanan();
  if (!host?.buatRencanaPemulihanArsipAudit || !host.pulihkanArsipAudit) return { berhasil: false, pesan: 'Host belum menyediakan rencana dan pemulihan arsip yang aman.' };
  if (!/^audit-[a-f0-9]{24}\.nas-archive\.json$/.test(nama)) return { berhasil: false, pesan: 'Nama arsip tidak valid.' };
  try {
    const rawPlan = await host.buatRencanaPemulihanArsipAudit({ nama });
    if (!rawPlan || typeof rawPlan !== 'object' || Array.isArray(rawPlan)) throw new Error();
    const plan = rawPlan as Record<string, unknown>;
    if (plan.berhasil !== true || !plan.rencana || typeof plan.rencana !== 'object' || Array.isArray(plan.rencana)) {
      return { berhasil: false, pesan: typeof plan.pesan === 'string' ? plan.pesan.slice(0, 240) : 'Rencana pemulihan tidak dapat dibuat.' };
    }
    const rencana = plan.rencana as Record<string, unknown>;
    if (rencana.nama !== nama || typeof rencana.sha256 !== 'string' || !/^[a-f0-9]{64}$/.test(rencana.sha256) ||
        !Number.isSafeInteger(rencana.ukuranByte) || (rencana.ukuranByte as number) < 1) {
      return { berhasil: false, pesan: 'Rencana pemulihan dari host tidak memenuhi kontrak keamanan.' };
    }
    const raw = await host.pulihkanArsipAudit({ nama, sha256: rencana.sha256, ukuranByte: rencana.ukuranByte as number });
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) throw new Error();
    const data = raw as Record<string, unknown>;
    return { berhasil: data.berhasil === true, dibatalkan: data.dibatalkan === true,
      pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : data.berhasil === true ? 'Arsip berhasil dipulihkan.' : 'Pemulihan ditolak host.' };
  } catch { return { berhasil: false, pesan: 'Host gagal membuat rencana atau memulihkan arsip audit.' }; }
}

export interface StatusRetensiAuditNAS {
  tersedia: boolean; aktif: boolean; jumlahArsip: number; totalByte: number;
  maksJumlahArsip: number | null; maksTotalByte: number | null; pesan: string;
}
export async function statusRetensiAuditNAS(): Promise<StatusRetensiAuditNAS> {
  const host = layanan();
  const gagal = (pesan: string): StatusRetensiAuditNAS => ({ tersedia: false, aktif: false, jumlahArsip: 0, totalByte: 0, maksJumlahArsip: null, maksTotalByte: null, pesan });
  if (!host?.statusRetensiAudit) return gagal('Host belum menyediakan status retensi arsip.');
  try {
    const raw = await host.statusRetensiAudit();
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) return gagal('Respons retensi host tidak valid.');
    const d = raw as Record<string, unknown>;
    if (d.berhasil !== true || typeof d.aktif !== 'boolean' || !Number.isSafeInteger(d.jumlahArsip) || (d.jumlahArsip as number) < 0 ||
        !Number.isSafeInteger(d.totalByte) || (d.totalByte as number) < 0 ||
        (d.maksJumlahArsip !== null && (!Number.isSafeInteger(d.maksJumlahArsip) || (d.maksJumlahArsip as number) < 1)) ||
        (d.maksTotalByte !== null && (!Number.isSafeInteger(d.maksTotalByte) || (d.maksTotalByte as number) < 1))) {
      return gagal(typeof d.pesan === 'string' ? d.pesan.slice(0, 240) : 'Status retensi tidak lolos validasi.');
    }
    return { tersedia: true, aktif: d.aktif, jumlahArsip: d.jumlahArsip as number, totalByte: d.totalByte as number,
      maksJumlahArsip: d.maksJumlahArsip as number | null, maksTotalByte: d.maksTotalByte as number | null,
      pesan: typeof d.pesan === 'string' ? d.pesan.slice(0, 240) : 'Status retensi diverifikasi.' };
  } catch { return gagal('Host gagal membaca status retensi arsip.'); }
}
export async function terapkanRetensiAuditNAS(): Promise<{ berhasil: boolean; pesan: string }> {
  const host = layanan();
  if (!host?.terapkanRetensiAudit) return { berhasil: false, pesan: 'Host belum menyediakan penerapan retensi arsip.' };
  try {
    const raw = await host.terapkanRetensiAudit();
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) throw new Error();
    const d = raw as Record<string, unknown>;
    return { berhasil: d.berhasil === true, pesan: typeof d.pesan === 'string' ? d.pesan.slice(0, 240) : d.berhasil === true ? 'Retensi selesai.' : 'Retensi ditolak host.' };
  } catch { return { berhasil: false, pesan: 'Host gagal menerapkan retensi arsip.' }; }
}

export async function eksporArsipAuditNAS(nama: string): Promise<{ berhasil: boolean; dibatalkan?: boolean; pesan: string }> {
  const host = layanan();
  if (!host?.eksporArsipAudit) return { berhasil: false, pesan: 'Host belum menyediakan ekspor arsip melalui dialog native.' };
  if (!/^audit-[a-f0-9]{24}\.nas-archive\.json$/.test(nama)) return { berhasil: false, pesan: 'Nama arsip tidak valid.' };
  try {
    const raw = await host.eksporArsipAudit({ nama });
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) throw new Error();
    const d = raw as Record<string, unknown>;
    return { berhasil: d.berhasil === true, dibatalkan: d.dibatalkan === true,
      pesan: typeof d.pesan === 'string' ? d.pesan.slice(0, 240) : d.berhasil === true ? 'Ekspor berhasil.' : 'Ekspor ditolak host.' };
  } catch { return { berhasil: false, pesan: 'Host gagal mengekspor arsip audit.' }; }
}


export interface StatusSiklusKunciAuditNAS {
  tersedia: boolean;
  status: string;
  idAktif?: string;
  pesan: string;
}
function validasiResponsHost(raw: unknown): Record<string, unknown> | null {
  return raw && typeof raw === 'object' && !Array.isArray(raw) ? raw as Record<string, unknown> : null;
}
export async function statusSiklusKunciAuditNAS(): Promise<StatusSiklusKunciAuditNAS> {
  const host = layanan();
  if (!host?.statusSiklusKunciArsipAudit) return { tersedia: false, status: 'belum_dikonfigurasi', pesan: 'Host belum menyediakan pengelolaan siklus kunci.' };
  try {
    const data = validasiResponsHost(await host.statusSiklusKunciArsipAudit());
    if (!data || data.berhasil !== true || typeof data.idAktif !== 'string' || !/^[a-zA-Z0-9._-]{1,80}$/.test(data.idAktif)) {
      return { tersedia: false, status: typeof data?.status === 'string' ? data.status.slice(0, 64) : 'tidak_tersedia',
        pesan: typeof data?.pesan === 'string' ? data.pesan.slice(0, 240) : 'Status kunci tidak lolos validasi atau akses administrator ditolak.' };
    }
    return { tersedia: true, status: 'siap', idAktif: data.idAktif, pesan: 'Kunci aktif dibaca dari penyimpanan rahasia OS.' };
  } catch { return { tersedia: false, status: 'gagal', pesan: 'Host gagal membaca status siklus kunci.' }; }
}
export async function buatKunciArsipAuditNAS(): Promise<{ berhasil: boolean; id?: string; pesan: string }> {
  const host = layanan();
  if (!host?.buatKunciArsipAudit) return { berhasil: false, pesan: 'Host belum menyediakan pembuatan kunci native.' };
  try {
    const data = validasiResponsHost(await host.buatKunciArsipAudit());
    if (!data) throw new Error();
    const id = typeof data.id === 'string' && /^[a-zA-Z0-9._-]{1,80}$/.test(data.id) ? data.id : undefined;
    return { berhasil: data.berhasil === true && Boolean(id), ...(id ? { id } : {}),
      pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : 'Pembuatan kunci ditolak host.' };
  } catch { return { berhasil: false, pesan: 'Host gagal membuat kunci arsip.' }; }
}
export async function aktifkanKunciArsipAuditNAS(id: string): Promise<{ berhasil: boolean; pesan: string }> {
  const host = layanan();
  if (!host?.aktifkanKunciArsipAudit) return { berhasil: false, pesan: 'Host belum menyediakan aktivasi kunci native.' };
  if (typeof id !== 'string' || !/^[a-zA-Z0-9._-]{1,80}$/.test(id)) return { berhasil: false, pesan: 'ID kunci tidak valid.' };
  try {
    const data = validasiResponsHost(await host.aktifkanKunciArsipAudit({ id }));
    return { berhasil: data?.berhasil === true, pesan: typeof data?.pesan === 'string' ? data.pesan.slice(0, 240) : 'Aktivasi kunci ditolak host.' };
  } catch { return { berhasil: false, pesan: 'Host gagal mengaktifkan kunci tersimpan.' }; }
}


export interface HasilKompatibilitasArsipAuditNAS {
  tersedia: boolean;
  kompatibel: boolean;
  jumlahArsip: number;
  jumlahTerverifikasi: number;
  jumlahGagal: number;
  gagal: Array<{ nama: string; alasan: string }>;
  pesan: string;
}
export async function periksaKompatibilitasArsipAuditNAS(): Promise<HasilKompatibilitasArsipAuditNAS> {
  const gagal = (pesan: string): HasilKompatibilitasArsipAuditNAS => ({
    tersedia: false, kompatibel: false, jumlahArsip: 0, jumlahTerverifikasi: 0, jumlahGagal: 0, gagal: [], pesan,
  });
  const host = layanan();
  if (!host?.periksaKompatibilitasArsipAudit) return gagal('Host belum menyediakan pemeriksaan kompatibilitas arsip.');
  try {
    const raw = await host.periksaKompatibilitasArsipAudit();
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) return gagal('Respons pemeriksaan kompatibilitas tidak valid.');
    const data = raw as Record<string, unknown>;
    if (data.berhasil !== true || typeof data.kompatibel !== 'boolean' ||
        !Number.isSafeInteger(data.jumlahArsip) || (data.jumlahArsip as number) < 0 || (data.jumlahArsip as number) > 200 ||
        !Number.isSafeInteger(data.jumlahTerverifikasi) || (data.jumlahTerverifikasi as number) < 0 ||
        !Number.isSafeInteger(data.jumlahGagal) || (data.jumlahGagal as number) < 0 ||
        !Array.isArray(data.gagal) || data.gagal.length > 200 ||
        (data.jumlahTerverifikasi as number) + (data.jumlahGagal as number) !== data.jumlahArsip ||
        data.gagal.length !== data.jumlahGagal || data.kompatibel !== (data.jumlahGagal === 0)) {
      return gagal(typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : 'Hasil pemeriksaan tidak lolos validasi.');
    }
    const daftar: Array<{ nama: string; alasan: string }> = [];
    for (const item of data.gagal) {
      if (!item || typeof item !== 'object' || Array.isArray(item)) return gagal('Daftar arsip bermasalah tidak valid.');
      const e = item as Record<string, unknown>;
      if (typeof e.nama !== 'string' || !/^audit-[a-f0-9]{24}\.nas-archive\.json$/.test(e.nama) ||
          typeof e.alasan !== 'string' || e.alasan.length > 240) return gagal('Data arsip bermasalah tidak lolos validasi.');
      daftar.push({ nama: e.nama, alasan: e.alasan });
    }
    return {
      tersedia: true, kompatibel: data.kompatibel,
      jumlahArsip: data.jumlahArsip as number,
      jumlahTerverifikasi: data.jumlahTerverifikasi as number,
      jumlahGagal: data.jumlahGagal as number,
      gagal: daftar,
      pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : 'Pemeriksaan kompatibilitas selesai.',
    };
  } catch { return gagal('Host gagal memeriksa kompatibilitas arsip audit.'); }
}

export async function cadangkanKunciAuditNAS(id: string, kataSandi: string): Promise<{ berhasil: boolean; metadataTercatat?: boolean; pesan: string }> {
  const host = layanan();
  if (!host?.cadangkanKunciArsipAudit) return { berhasil: false, pesan: 'Host belum menyediakan dialog cadangan kunci native.' };
  if (typeof id !== 'string' || !/^[a-zA-Z0-9._-]{1,80}$/.test(id) || typeof kataSandi !== 'string' || kataSandi.length < 12 || new TextEncoder().encode(kataSandi).length > 1024) return { berhasil: false, pesan: 'ID atau kata sandi cadangan tidak memenuhi ketentuan.' };
  try {
    const data = validasiResponsHost(await host.cadangkanKunciArsipAudit({ id, kataSandi }));
    return { berhasil: data?.berhasil === true, ...(typeof data?.metadataTercatat === 'boolean' ? { metadataTercatat: data.metadataTercatat } : {}), pesan: typeof data?.pesan === 'string' ? data.pesan.slice(0, 240) : 'Cadangan kunci ditolak host.' };
  } catch { return { berhasil: false, pesan: 'Host gagal membuat cadangan kunci.' }; }
}
export async function pulihkanCadanganKunciAuditNAS(kataSandi: string): Promise<{ berhasil: boolean; id?: string; aktif: false; pesan: string }> {
  const host = layanan();
  if (!host?.pulihkanCadanganKunciArsipAudit) return { berhasil: false, aktif: false, pesan: 'Host belum menyediakan dialog pemulihan kunci native.' };
  if (typeof kataSandi !== 'string' || kataSandi.length < 12 || new TextEncoder().encode(kataSandi).length > 1024) return { berhasil: false, aktif: false, pesan: 'Kata sandi pemulihan tidak memenuhi ketentuan.' };
  try {
    const data = validasiResponsHost(await host.pulihkanCadanganKunciArsipAudit({ kataSandi }));
    const id = typeof data?.id === 'string' && /^[a-zA-Z0-9._-]{1,80}$/.test(data.id) ? data.id : undefined;
    return { berhasil: data?.berhasil === true && Boolean(id) && data.aktif === false, ...(id ? { id } : {}), aktif: false, pesan: typeof data?.pesan === 'string' ? data.pesan.slice(0, 240) : 'Pemulihan kunci ditolak host.' };
  } catch { return { berhasil: false, aktif: false, pesan: 'Host gagal memulihkan cadangan kunci.' }; }
}

export interface StatusCadanganKunciAuditNAS {
  tersedia: boolean;
  terakhirDisimpanPada: string | null;
  idKunci: string | null;
  ukuranByte: number | null;
  integritas: 'terverifikasi' | 'hilang' | 'berubah' | 'tidak_dapat_diperiksa';
  pesan: string;
}
export async function statusCadanganKunciAuditNAS(): Promise<StatusCadanganKunciAuditNAS> {
  const gagal = (pesan: string): StatusCadanganKunciAuditNAS => ({
    tersedia: false, terakhirDisimpanPada: null, idKunci: null, ukuranByte: null, integritas: 'tidak_dapat_diperiksa', pesan,
  });
  const host = layanan();
  if (!host?.statusCadanganKunciArsipAudit) return gagal('Host belum menyediakan status cadangan native.');
  try {
    const data = validasiResponsHost(await host.statusCadanganKunciArsipAudit());
    if (!data || data.berhasil !== true || typeof data.tersedia !== 'boolean') return gagal(
      typeof data?.pesan === 'string' ? data.pesan.slice(0, 240) : 'Status cadangan tidak lolos validasi.',
    );
    if (!data.tersedia) return { tersedia: false, terakhirDisimpanPada: null, idKunci: null, ukuranByte: null, integritas: 'tidak_dapat_diperiksa',
      pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : 'Belum ada cadangan yang tercatat.' };
    const waktu = typeof data.terakhirDisimpanPada === 'string' ? new Date(data.terakhirDisimpanPada) : null;
    if (!waktu || !Number.isFinite(waktu.getTime()) || waktu.toISOString() !== data.terakhirDisimpanPada ||
        typeof data.idKunci !== 'string' || !/^[a-zA-Z0-9._-]{1,80}$/.test(data.idKunci) ||
        !Number.isSafeInteger(data.ukuranByte) || (data.ukuranByte as number) < 1 || (data.ukuranByte as number) > 16 * 1024) {
      return gagal('Metadata cadangan tidak valid atau tidak lengkap.');
    }
    const integritas = data.integritas === 'terverifikasi' || data.integritas === 'hilang' || data.integritas === 'berubah' || data.integritas === 'tidak_dapat_diperiksa'
      ? data.integritas : 'tidak_dapat_diperiksa';
    return { tersedia: true, terakhirDisimpanPada: waktu.toISOString(), idKunci: data.idKunci,
      ukuranByte: data.ukuranByte as number, integritas,
      pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 240) : 'Status integritas cadangan diterima dari host native.' };
  } catch { return gagal('Host gagal membaca status cadangan kunci.'); }
}


export interface StatusDialogKonfirmasiArsipAuditNAS {
  tersedia: boolean;
  platform: 'win32' | 'linux' | 'darwin' | 'tidak_dikenal';
  metode: string;
  executable: string | null;
  sesiGrafis: boolean;
  pesan: string;
}
export async function statusDialogKonfirmasiArsipAuditNAS(): Promise<StatusDialogKonfirmasiArsipAuditNAS> {
  const gagal = (pesan: string): StatusDialogKonfirmasiArsipAuditNAS => ({
    tersedia: false, platform: 'tidak_dikenal', metode: 'Tidak tersedia',
    executable: null, sesiGrafis: false, pesan,
  });
  const host = layanan();
  if (!host?.statusDialogKonfirmasiArsipAudit) return gagal('Host belum menyediakan pemeriksaan kesiapan dialog native.');
  try {
    const raw = await host.statusDialogKonfirmasiArsipAudit();
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) return gagal('Respons status dialog native tidak valid.');
    const data = raw as Record<string, unknown>;
    const platform = data.platform;
    if (data.berhasil !== true ||
        !['win32', 'linux', 'darwin', 'tidak_dikenal'].includes(String(platform)) ||
        typeof data.metode !== 'string' || data.metode.length > 40 ||
        !(data.executable === null || (typeof data.executable === 'string' && data.executable.length <= 80)) ||
        typeof data.sesiGrafis !== 'boolean' || typeof data.tersedia !== 'boolean' ||
        typeof data.alasan !== 'string' || data.alasan.length > 240) {
      return gagal(typeof data.alasan === 'string' ? data.alasan.slice(0, 240) : 'Status dialog native tidak lolos validasi.');
    }
    return {
      tersedia: data.tersedia,
      platform: platform as StatusDialogKonfirmasiArsipAuditNAS['platform'],
      metode: data.metode,
      executable: data.executable as string | null,
      sesiGrafis: data.sesiGrafis,
      pesan: data.alasan,
    };
  } catch { return gagal('Host gagal memeriksa kesiapan dialog native.'); }
}
