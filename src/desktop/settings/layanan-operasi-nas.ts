/**
 * Fase 339 — gerbang operasi paket NAS untuk UI desktop.
 * UI hanya memakai token pratinjau host; tidak pernah mengirim jalur filesystem.
 */
export interface PratinjauPaketNASDesktop {
  idPratinjau: string;
  idAplikasi: string;
  nama: string;
  versi: string;
  penerbit: string;
  ditandatangani: boolean;
  penerbitTepercaya: boolean;
  targetKompatibel: boolean;
  ukuranByte: number;
  izin: string[];
  dapatDipasang: boolean;
  alasan: string[];
}

export interface HasilOperasiNASDesktop {
  berhasil: boolean;
  pesan: string;
  idAplikasi?: string;
  nama?: string;
  versi?: string;
}

export interface KesiapanHostNASDesktop {
  tersedia: boolean;
  pesan: string;
  alasan: string[];
}
interface StatusHostNASDesktop {
  tersedia: boolean;
  api: number;
  kemampuan: {
    pemilihBerkasNative: boolean;
    otorisasiAdministrator: boolean;
    auditPersisten: boolean;
    direktoriTerlindungi: boolean;
    trustStoreTerlindungi: boolean;
    verifikasiDependensi: boolean;
    jurnalTransaksi: boolean;
    pemulihanOtomatis: boolean;
    isolasiPaket: boolean;
    validasiDependensiSaatCommit: boolean;
  };
  alasan: string[];
}
export interface LayananOperasiNASDesktop {
  pratinjauPemasangan(): Promise<unknown>;
  periksaDependensi(input: { idPratinjau: string }): Promise<unknown>;
  pasangDenganValidasiDependensi(input: {
    idPratinjau: string;
    izinDisetujui: string[];
    dependensiDiharapkan: Array<{
      id: string;
      versiDiminta: string;
      versiTerpasang: string | null;
      status: 'terpenuhi';
    }>;
  }): Promise<unknown>;
  hapus(input: { idAplikasi: string; konfirmasiId: string }): Promise<unknown>;
}

const ID_VALID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;
const TOKEN_VALID = /^[a-zA-Z0-9_-]{16,160}$/;
const IZIN_VALID = new Set(['berkas-baca','berkas-tulis','jaringan','kamera','mikrofon','lokasi','notifikasi']);

function layanan(): LayananOperasiNASDesktop | undefined {
  if (typeof window === 'undefined') return undefined;
  const host = (window as unknown as { nusantaraNative?: { versiApi: number; nas?: LayananOperasiNASDesktop } }).nusantaraNative;
  if (host?.versiApi !== 1 || !host.nas ||
      typeof host.nas.pratinjauPemasangan !== 'function' ||
      typeof host.nas.pasangDenganValidasiDependensi !== 'function' ||
      typeof host.nas.periksaDependensi !== 'function' ||
      typeof host.nas.hapus !== 'function') return undefined;
  return host.nas;
}


/**
 * Fase 400 — operasi NAS hanya boleh ditampilkan jika proses host melaporkan
 * seluruh kontrol keamanan wajib. Ketiadaan status selalu berarti ditolak.
 */
export async function bacaKesiapanHostNASDesktop(): Promise<KesiapanHostNASDesktop> {
  if (typeof window === 'undefined') {
    return { tersedia: false, pesan: 'Pemasangan .NAS hanya tersedia melalui host desktop tepercaya.', alasan: [] };
  }
  const host = window.nusantaraNative as (typeof window.nusantaraNative & {
    status?: () => Promise<unknown>;
    nas?: LayananOperasiNASDesktop;
  }) | undefined;
  if (!host || host.versiApi !== 1 || typeof host.status !== 'function' ||
      !host.nas || typeof host.nas.pratinjauPemasangan !== 'function' ||
      typeof host.nas.pasangDenganValidasiDependensi !== 'function' ||
      typeof host.nas.periksaDependensi !== 'function' || typeof host.nas.hapus !== 'function') {
    return {
      tersedia: false,
      pesan: 'Host desktop belum menghubungkan mesin NAS dan pemeriksaan keamanan native. Pemasangan serta penghapusan tetap dikunci.',
      alasan: ['API NAS atau pemeriksaan kesiapan host belum tersedia.'],
    };
  }
  let timer: ReturnType<typeof setTimeout> | undefined;
  try {
    const raw = await Promise.race([
      host.status(),
      new Promise<never>((_, reject) => { timer = setTimeout(() => reject(new Error('batas-waktu')), 5000); }),
    ]);
    if (!raw || typeof raw !== 'object' || Array.isArray(raw)) {
      return { tersedia: false, pesan: 'Status keamanan host tidak valid. Operasi NAS dikunci.', alasan: ['Respons status host tidak sesuai kontrak.'] };
    }
    const status = raw as Partial<StatusHostNASDesktop>;
    const kemampuan = status.kemampuan;
    const wajib: Array<keyof StatusHostNASDesktop['kemampuan']> = [
      'pemilihBerkasNative', 'otorisasiAdministrator', 'auditPersisten',
      'direktoriTerlindungi', 'trustStoreTerlindungi', 'verifikasiDependensi',
      'jurnalTransaksi', 'pemulihanOtomatis', 'isolasiPaket', 'validasiDependensiSaatCommit',
    ];
    if (status.api !== 1 || typeof status.tersedia !== 'boolean' || !kemampuan ||
        wajib.some(item => typeof kemampuan[item] !== 'boolean') ||
        !Array.isArray(status.alasan) ||
        !status.alasan.every(item => typeof item === 'string' && item.length <= 240)) {
      return { tersedia: false, pesan: 'Status keamanan host tidak lengkap. Operasi NAS dikunci.', alasan: ['Metadata kesiapan host tidak lolos validasi.'] };
    }
    const belumSiap = wajib.filter(item => kemampuan[item] !== true);
    const alasan = [...status.alasan];
    for (const item of belumSiap) alasan.push('Kontrol wajib belum siap: ' + item + '.');
    const tersedia = status.tersedia === true && belumSiap.length === 0;
    return {
      tersedia,
      pesan: tersedia
        ? 'Host mengonfirmasi pemilih native, otorisasi administrator, direktori, trust store, audit, dependensi, jurnal, pemulihan, dan isolasi paket siap.'
        : 'Pemasangan dan penghapusan .NAS dikunci sampai seluruh pemeriksaan keamanan host lulus.',
      alasan,
    };
  } catch {
    return {
      tersedia: false,
      pesan: 'Pemeriksaan keamanan host gagal atau melewati batas waktu. Tidak ada operasi sistem yang diizinkan.',
      alasan: ['Status host tidak dapat diverifikasi.'],
    };
  } finally {
    if (timer !== undefined) clearTimeout(timer);
  }
}

function hasilOperasi(value: unknown): HasilOperasiNASDesktop {
  if (!value || typeof value !== 'object' || Array.isArray(value)) {
    return { berhasil: false, pesan: 'Respons host NAS tidak valid.' };
  }
  const data = value as Record<string, unknown>;
  return {
    berhasil: data.berhasil === true,
    pesan: typeof data.pesan === 'string' ? data.pesan.slice(0, 300) : 'Host tidak memberikan keterangan operasi.',
    ...(typeof data.idAplikasi === 'string' ? { idAplikasi: data.idAplikasi } : {}),
    ...(typeof data.nama === 'string' ? { nama: data.nama } : {}),
    ...(typeof data.versi === 'string' ? { versi: data.versi } : {}),
  };
}

export async function pratinjauPaketNASDesktop(): Promise<{ tersedia: boolean; pratinjau?: PratinjauPaketNASDesktop; pesan: string }> {
  const host = layanan();
  if (!host) return { tersedia: false, pesan: 'Host belum menyediakan mesin pemasangan NAS API v1.' };
  const kesiapan = await bacaKesiapanHostNASDesktop();
  if (!kesiapan.tersedia) return { tersedia: false, pesan: kesiapan.pesan };
  try {
    const value = await host.pratinjauPemasangan();
    if (!value || typeof value !== 'object' || Array.isArray(value)) return { tersedia: true, pesan: 'Pratinjau paket dari host tidak valid.' };
    const p = value as Record<string, unknown>;
    const izinValid = Array.isArray(p.izin) && p.izin.length <= 128 &&
      p.izin.every(x => typeof x === 'string' && IZIN_VALID.has(x)) &&
      new Set(p.izin).size === p.izin.length;
    if (typeof p.idPratinjau !== 'string' || !TOKEN_VALID.test(p.idPratinjau) ||
        typeof p.idAplikasi !== 'string' || !ID_VALID.test(p.idAplikasi) ||
        typeof p.nama !== 'string' || !p.nama.trim() || p.nama.length > 120 ||
        typeof p.versi !== 'string' || p.versi.length > 80 ||
        typeof p.penerbit !== 'string' || p.penerbit.length > 160 ||
        typeof p.ditandatangani !== 'boolean' || typeof p.penerbitTepercaya !== 'boolean' ||
        typeof p.targetKompatibel !== 'boolean' || !Number.isSafeInteger(p.ukuranByte) ||
        (p.ukuranByte as number) < 0 || !izinValid || typeof p.dapatDipasang !== 'boolean' ||
        !Array.isArray(p.alasan) || p.alasan.length > 32 ||
        !p.alasan.every(x => typeof x === 'string' && x.length <= 240)) {
      return { tersedia: true, pesan: 'Pratinjau ditolak: metadata paket tidak memenuhi kontrak keamanan.' };
    }
    const pratinjau: PratinjauPaketNASDesktop = {
      idPratinjau:p.idPratinjau,idAplikasi:p.idAplikasi,nama:p.nama,versi:p.versi,penerbit:p.penerbit,
      ditandatangani:p.ditandatangani,penerbitTepercaya:p.penerbitTepercaya,
      targetKompatibel:p.targetKompatibel,ukuranByte:p.ukuranByte as number,
      izin:p.izin as string[],dapatDipasang:p.dapatDipasang,alasan:p.alasan as string[],
    };
    if (!pratinjau.ditandatangani || !pratinjau.penerbitTepercaya || !pratinjau.targetKompatibel) {
      pratinjau.dapatDipasang = false;
    }
    return { tersedia: true, pratinjau, pesan: pratinjau.dapatDipasang ? 'Paket lolos pratinjau host.' : 'Paket belum memenuhi kebijakan pemasangan aman.' };
  } catch {
    return { tersedia: true, pesan: 'Host gagal memeriksa paket NAS. Tidak ada perubahan sistem.' };
  }
}

export async function pasangPaketNASDesktop(
  idPratinjau: string,
  izinDisetujui: string[],
  dependensiDiharapkan: Array<{ id: string; versiDiminta: string; versiTerpasang: string | null; status: 'terpenuhi' }>,
): Promise<HasilOperasiNASDesktop> {
  const host = layanan();
  if (!host) return { berhasil:false,pesan:'Mesin pemasangan NAS belum tersedia pada host.' };
  const kesiapan = await bacaKesiapanHostNASDesktop();
  if (!kesiapan.tersedia) return { berhasil:false,pesan:kesiapan.pesan };
  if (!TOKEN_VALID.test(idPratinjau) || !Array.isArray(izinDisetujui) ||
      izinDisetujui.length > 128 || !izinDisetujui.every(x => IZIN_VALID.has(x)) ||
      new Set(izinDisetujui).size !== izinDisetujui.length ||
      !Array.isArray(dependensiDiharapkan) || dependensiDiharapkan.length > 128 ||
      !dependensiDiharapkan.every(item => item && ID_VALID.test(item.id) &&
        typeof item.versiDiminta === 'string' && item.versiDiminta.length <= 80 &&
        (item.versiTerpasang === null || (typeof item.versiTerpasang === 'string' && item.versiTerpasang.length <= 80)) &&
        item.status === 'terpenuhi') ||
      new Set(dependensiDiharapkan.map(item => item.id)).size !== dependensiDiharapkan.length) {
    return { berhasil:false,pesan:'Persetujuan pemasangan tidak valid.' };
  }
  try {
    return hasilOperasi(await host.pasangDenganValidasiDependensi({
      idPratinjau,
      izinDisetujui:[...izinDisetujui],
      dependensiDiharapkan:dependensiDiharapkan.map(item => ({ ...item })),
    }));
  }
  catch { return { berhasil:false,pesan:'Pemasangan gagal di host. Periksa jurnal transaksi dan status pemulihan.' }; }
}

export async function hapusPaketNASDesktop(idAplikasi: string, konfirmasiId: string): Promise<HasilOperasiNASDesktop> {
  const host = layanan();
  if (!host) return { berhasil:false,pesan:'Mesin penghapusan NAS belum tersedia pada host.' };
  const kesiapan = await bacaKesiapanHostNASDesktop();
  if (!kesiapan.tersedia) return { berhasil:false,pesan:kesiapan.pesan };
  if (!ID_VALID.test(idAplikasi) || konfirmasiId !== idAplikasi) {
    return { berhasil:false,pesan:'Konfirmasi penghapusan tidak cocok dengan ID aplikasi.' };
  }
  try { return hasilOperasi(await host.hapus({ idAplikasi, konfirmasiId })); }
  catch { return { berhasil:false,pesan:'Penghapusan gagal di host. Instalasi dipertahankan untuk pemeriksaan.' }; }
}
