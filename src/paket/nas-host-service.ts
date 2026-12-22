/**
 * Fase 340 — layanan operasi NAS di sisi host tepercaya.
 * Modul ini adalah orkestrator host, bukan kode renderer. Implementasi host wajib
 * menyuntikkan pemilih berkas native, mesin paket NAS, otorisasi administrator,
 * direktori instalasi tetap, dan audit yang persisten.
 */
export interface PratinjauHostNAS {
  idAplikasi: string; nama: string; versi: string; penerbit: string;
  ditandatangani: boolean; penerbitTepercaya: boolean; targetKompatibel: boolean;
  ukuranByte: number; izin: string[]; dapatDipasang: boolean; alasan: string[];
}
export interface AplikasiHostNAS { id: string; nama: string; versi: string; }
export interface MesinPaketHostNAS {
  pilihPaketNAS(): Promise<string | null>;
  periksaPaketNAS(jalurTerpilih: string): Promise<PratinjauHostNAS>;
  pasangPaketNAS(jalurTerpilih: string, izinDisetujui: string[]): Promise<{ sukses: boolean; idAplikasi?: string; nama?: string; versi?: string; pesan: string }>;
  daftarAplikasiNAS(): Promise<AplikasiHostNAS[]>;
  hapusPaketNAS(idAplikasi: string): Promise<{ sukses: boolean; pesan: string }>;
}
export interface OtorisasiHostNAS {
  autorisasiAdministrator(tindakan: 'pasang' | 'hapus', idAplikasi: string): Promise<boolean>;
  catatAudit(entri: { tindakan: 'pratinjau' | 'pasang' | 'hapus'; idAplikasi?: string; berhasil: boolean; alasan: string; waktu: string }): Promise<void>;
  buatTokenAman(): string;
  sekarang(): number;
}
export interface OpsiLayananHostNAS {
  mesin: MesinPaketHostNAS; otorisasi: OtorisasiHostNAS;
  masaBerlakuPratinjauMs?: number; batasPratinjauAktif?: number;
}
interface TiketPratinjauNAS {
  token: string; jalurTerpilih: string; pratinjau: PratinjauHostNAS; kedaluwarsaPada: number;
}
const ID_VALID = /^[a-z0-9][a-z0-9._-]{0,119}$/i;
const TOKEN_VALID = /^[A-Za-z0-9_-]{16,160}$/;
const IZIN_VALID = new Set(['berkas-baca','berkas-tulis','jaringan','kamera','mikrofon','lokasi','notifikasi']);
function responsGagal(pesan: string) { return { berhasil: false, pesan }; }
function validasiPratinjau(value: PratinjauHostNAS): string | undefined {
  if (!value || typeof value !== 'object' || !ID_VALID.test(value.idAplikasi) ||
      typeof value.nama !== 'string' || !value.nama.trim() || value.nama.length > 120 ||
      typeof value.versi !== 'string' || value.versi.length > 80 ||
      typeof value.penerbit !== 'string' || value.penerbit.length > 160 ||
      typeof value.ditandatangani !== 'boolean' || typeof value.penerbitTepercaya !== 'boolean' ||
      typeof value.targetKompatibel !== 'boolean' || !Number.isSafeInteger(value.ukuranByte) ||
      value.ukuranByte < 0 || !Array.isArray(value.izin) || value.izin.length > 128 ||
      !value.izin.every(izin => typeof izin === 'string' && IZIN_VALID.has(izin)) ||
      new Set(value.izin).size !== value.izin.length || typeof value.dapatDipasang !== 'boolean' ||
      !Array.isArray(value.alasan) || value.alasan.length > 32 ||
      !value.alasan.every(alasan => typeof alasan === 'string' && alasan.length <= 240)) {
    return 'Metadata hasil pemeriksaan paket NAS tidak valid.';
  }
  if (!value.ditandatangani) return 'Paket NAS wajib memiliki tanda tangan Ed25519 yang valid.';
  if (!value.penerbitTepercaya) return 'Penerbit paket belum dipercaya oleh trust store host.';
  if (!value.targetKompatibel) return 'Target atau ABI paket tidak kompatibel dengan host.';
  if (!value.dapatDipasang) return value.alasan.join(' ') || 'Paket tidak lolos kebijakan pemasangan host.';
  return undefined;
}
/** Membuat API yang diekspos host sebagai window.nusantaraNative.nas versi 1. */
export function buatLayananHostNAS(opsi: OpsiLayananHostNAS) {
  const tiket = new Map<string, TiketPratinjauNAS>();
  // Reservasi menutup celah race ketika beberapa pratinjau melewati await audit bersamaan.
  const reservasiPratinjau = new Set<string>();
  const masaBerlaku = opsi.masaBerlakuPratinjauMs ?? 120_000;
  const batasAktif = opsi.batasPratinjauAktif ?? 8;
  const audit = async (tindakan: 'pratinjau'|'pasang'|'hapus', berhasil: boolean, alasan: string, idAplikasi?: string) => {
    try {
      await opsi.otorisasi.catatAudit({ tindakan, berhasil, alasan: alasan.slice(0,500), idAplikasi, waktu: new Date(opsi.otorisasi.sekarang()).toISOString() });
    } catch { throw new Error('Pencatatan audit host gagal; operasi dihentikan.'); }
  };
  const bersihkanTiket = () => {
    const sekarang = opsi.otorisasi.sekarang();
    for (const [token,item] of tiket) if (item.kedaluwarsaPada <= sekarang) tiket.delete(token);
  };
  return {
    async pratinjauPemasangan(): Promise<unknown> {
      bersihkanTiket();
      try {
        if (tiket.size + reservasiPratinjau.size >= batasAktif)
          return responsGagal('Terlalu banyak pratinjau aktif; ulangi setelah beberapa saat.');
        const jalur = await opsi.mesin.pilihPaketNAS();
        if (!jalur) return responsGagal('Pemilihan paket dibatalkan.');
        const hasil = await opsi.mesin.periksaPaketNAS(jalur);
        const alasan = validasiPratinjau(hasil);
        if (alasan) { await audit('pratinjau',false,alasan,hasil?.idAplikasi); return responsGagal(alasan); }
        if (tiket.size + reservasiPratinjau.size >= batasAktif)
          return responsGagal('Terlalu banyak pratinjau aktif; ulangi setelah beberapa saat.');
        const token = opsi.otorisasi.buatTokenAman();
        if (!TOKEN_VALID.test(token) || tiket.has(token) || reservasiPratinjau.has(token))
          throw new Error('Pembangkit token aman host menghasilkan token tidak valid atau duplikat.');
        reservasiPratinjau.add(token);
        try {
          // Audit harus berhasil sebelum tiket dipublikasikan. Reservasi membatasi
          // konkurensi tanpa menerbitkan tiket yang belum tercatat dalam audit.
          await audit('pratinjau',true,'Paket lolos verifikasi host.',hasil.idAplikasi);
          tiket.set(token,{token,jalurTerpilih:jalur,pratinjau:hasil,kedaluwarsaPada:opsi.otorisasi.sekarang()+masaBerlaku});
          return {idPratinjau:token,...hasil};
        } finally {
          reservasiPratinjau.delete(token);
        }
      } catch {
        // Error native dapat memuat jalur lokal, nama akun, atau detail internal.
        // Jangan teruskan pesan exception mentah ke renderer/UI.
        return responsGagal('Host gagal membuat pratinjau NAS. Detail internal disembunyikan demi keamanan.');
      }
    },
    async pasang(input: {idPratinjau:string;izinDisetujui:string[]}): Promise<unknown> {
      bersihkanTiket();
      if (!input || typeof input.idPratinjau !== 'string' || !TOKEN_VALID.test(input.idPratinjau) ||
          !Array.isArray(input.izinDisetujui) || input.izinDisetujui.length>128 ||
          !input.izinDisetujui.every(izin=>typeof izin==='string'&&IZIN_VALID.has(izin)) ||
          new Set(input.izinDisetujui).size!==input.izinDisetujui.length) return responsGagal('Token pratinjau atau daftar izin tidak valid.');
      const item=tiket.get(input.idPratinjau);
      if(!item||item.kedaluwarsaPada<=opsi.otorisasi.sekarang()){tiket.delete(input.idPratinjau);return responsGagal('Pratinjau tidak ditemukan, kedaluwarsa, atau sudah digunakan.');}
      tiket.delete(input.idPratinjau);
      const alasan=validasiPratinjau(item.pratinjau);
      if(alasan)return responsGagal(alasan);
      if(input.izinDisetujui.some(izin=>!item.pratinjau.izin.includes(izin)))return responsGagal('Persetujuan memuat izin yang tidak diminta oleh paket.');
      let operasiDimulai=false;
      try {
        const diizinkan=await opsi.otorisasi.autorisasiAdministrator('pasang',item.pratinjau.idAplikasi);
        if(!diizinkan){
          try { await audit('pasang',false,'Otorisasi administrator ditolak.',item.pratinjau.idAplikasi); }
          catch { return responsGagal('Audit host gagal; pemasangan tidak dijalankan. Periksa kesiapan host.'); }
          return responsGagal('Pemasangan memerlukan persetujuan administrator host.');
        }
        // Mesin host wajib memeriksa ulang signature, trust store, ABI dan integritas tepat sebelum ekstraksi.
        operasiDimulai=true;
        const hasil=await opsi.mesin.pasangPaketNAS(item.jalurTerpilih,[...input.izinDisetujui]);
        let auditGagal=false;
        try { await audit('pasang',hasil.sukses,hasil.pesan,item.pratinjau.idAplikasi); }
        catch { auditGagal=true; }
        const pesan=auditGagal
          ? (hasil.sukses ? 'Paket berhasil dipasang, tetapi pencatatan audit gagal. Periksa jurnal host sebelum operasi berikutnya.' : 'Pemasangan tidak berhasil dan pencatatan audit gagal. Periksa jurnal host.')
          : hasil.pesan;
        return {berhasil:hasil.sukses,pesan,...(hasil.idAplikasi?{idAplikasi:hasil.idAplikasi}:{}),...(hasil.nama?{nama:hasil.nama}:{}),...(hasil.versi?{versi:hasil.versi}:{})};
      } catch {
        try{await audit('pasang',false,'Hasil operasi host tidak dapat dipastikan.',item.pratinjau.idAplikasi);}catch{}
        return operasiDimulai
          ? {berhasil:false,hasilTidakDiketahui:true,pesan:'Host tidak dapat memastikan hasil pemasangan. Periksa jurnal transaksi sebelum mencoba kembali.'}
          : responsGagal('Pemasangan gagal sebelum perubahan sistem dijalankan.');
      }
    },
    async hapus(input:{idAplikasi:string;konfirmasiId:string}):Promise<unknown>{
      if(!input||typeof input.idAplikasi!=='string'||!ID_VALID.test(input.idAplikasi)||input.konfirmasiId!==input.idAplikasi)return responsGagal('Konfirmasi penghapusan tidak cocok dengan ID aplikasi.');
      let operasiDimulai=false;
      try{
        const inventaris=await opsi.mesin.daftarAplikasiNAS();
        const aplikasi=inventaris.find(item=>item.id===input.idAplikasi);
        if(!aplikasi)return responsGagal('Aplikasi tidak ditemukan dalam inventaris NAS host.');
        const diizinkan=await opsi.otorisasi.autorisasiAdministrator('hapus',aplikasi.id);
        if(!diizinkan){
          try { await audit('hapus',false,'Otorisasi administrator ditolak.',aplikasi.id); }
          catch { return responsGagal('Audit host gagal; penghapusan tidak dijalankan. Periksa kesiapan host.'); }
          return responsGagal('Penghapusan memerlukan persetujuan administrator host.');
        }
        operasiDimulai=true;
        const hasil=await opsi.mesin.hapusPaketNAS(aplikasi.id);
        let auditGagal=false;
        try { await audit('hapus',hasil.sukses,hasil.pesan,aplikasi.id); }
        catch { auditGagal=true; }
        const pesan=auditGagal
          ? (hasil.sukses ? 'Aplikasi berhasil dihapus, tetapi pencatatan audit gagal. Periksa jurnal host sebelum operasi berikutnya.' : 'Penghapusan tidak berhasil dan pencatatan audit gagal. Periksa jurnal host.')
          : hasil.pesan;
        return {berhasil:hasil.sukses,pesan,...(hasil.sukses?{idAplikasi:aplikasi.id,nama:aplikasi.nama,versi:aplikasi.versi}:{})};
      }catch{
        try{await audit('hapus',false,'Hasil operasi host tidak dapat dipastikan.',input.idAplikasi);}catch{}
        return operasiDimulai
          ? {berhasil:false,hasilTidakDiketahui:true,pesan:'Host tidak dapat memastikan hasil penghapusan. Periksa jurnal transaksi sebelum mencoba kembali.'}
          : responsGagal('Penghapusan gagal sebelum perubahan sistem dijalankan.');
      }
    },
  };
}
