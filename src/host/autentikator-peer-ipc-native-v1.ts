/**
 * Fase 518 — autentikasi peer IPC native v1.
 *
 * Semua primitive keamanan dan pembacaan kredensial OS disediakan host
 * tepercaya. Modul ini mengatur state machine, anti-replay, masa berlaku,
 * dan pengikatan sesi ke koneksi; tidak mengimplementasikan kriptografi sendiri.
 */
import type { SesiTepercayaIPCNativeV1 } from './dispatcher-ipc-layanan-sistem-native-v1';

export interface IdentitasPeerTerautentikasiIPCNativeV1 {
  /** ID koneksi dibuat host, bukan dikirim renderer. */
  readonly idPeer: string;
  /** Principal stabil yang dipetakan oleh host dari kredensial OS. */
  readonly subjek: string;
  /** Fingerprint/kredensial publik yang telah diverifikasi OS; bukan rahasia. */
  readonly sidikKredensial: string;
}

export interface TantanganPeerIPCNativeV1 {
  readonly idTantangan: string;
  readonly nonce: string;
  readonly versiProtokol: 1;
  readonly berlakuSampai: number;
}

export interface SesiPeerIPCNativeV1 extends SesiTepercayaIPCNativeV1 {
  readonly idPeer: string;
  readonly sidikKredensial: string;
  readonly berlakuSampai: number;
}

export interface PenyediaKeamananPeerIPCNativeV1 {
  /** Membaca kredensial peer dari OS/transport lokal tepercaya. */
  bacaIdentitasPeerTerautentikasi(idKoneksi: string): Promise<IdentitasPeerTerautentikasiIPCNativeV1 | null>;
  /** Menghasilkan nonce kriptografis acak; implementasi host wajib CSPRNG. */
  buatNilaiAcak(panjangByte: number): Promise<string>;
  /**
   * Verifikasi proof kriptografis dengan kunci terikat pada kredensial peer.
   * Implementasi host wajib memakai primitive standar (mis. Ed25519/ECDSA)
   * dan memverifikasi seluruh konteks domain/protokol yang diterima.
   */
  verifikasiBukti(input: {
    readonly identitas: IdentitasPeerTerautentikasiIPCNativeV1;
    readonly idKoneksi: string;
    readonly idTantangan: string;
    readonly nonce: string;
    readonly versiProtokol: 1;
    readonly bukti: string;
  }): Promise<boolean>;
  sekarang?(): number;
  masaBerlakuTantanganMs?: number;
  masaBerlakuSesiMs?: number;
  jumlahTantanganMaksimum?: number;
}

export interface HasilTantanganPeerIPCNativeV1 {
  readonly berhasil: true;
  readonly tantangan: TantanganPeerIPCNativeV1;
}

export type HasilAutentikasiPeerIPCNativeV1 =
  | { readonly berhasil: true; readonly sesi: SesiPeerIPCNativeV1 }
  | { readonly berhasil: false; readonly kode: 'KONEKSI_TIDAK_VALID' | 'IDENTITAS_TIDAK_VALID' | 'TANTANGAN_TIDAK_VALID' | 'TANTANGAN_KEDALUWARSA' | 'BUKTI_TIDAK_VALID' | 'GAGAL'; readonly pesan: string };

interface TantanganTersimpan {
  readonly idKoneksi: string;
  readonly identitas: IdentitasPeerTerautentikasiIPCNativeV1;
  readonly nonce: string;
  readonly berlakuSampai: number;
}

const REGEX_ID = /^[A-Za-z0-9_-]{8,128}$/;
const REGEX_ACAK = /^[A-Za-z0-9_-]{32,128}$/;

function identitasValid(v: IdentitasPeerTerautentikasiIPCNativeV1 | null): v is IdentitasPeerTerautentikasiIPCNativeV1 {
  return !!v && REGEX_ID.test(v.idPeer) &&
    typeof v.subjek === 'string' && v.subjek.trim().length > 0 && v.subjek.length <= 160 &&
    typeof v.sidikKredensial === 'string' && REGEX_ACAK.test(v.sidikKredensial);
}
function samaIdentitas(a: IdentitasPeerTerautentikasiIPCNativeV1, b: IdentitasPeerTerautentikasiIPCNativeV1): boolean {
  return a.idPeer === b.idPeer && a.subjek === b.subjek && a.sidikKredensial === b.sidikKredensial;
}
function gagal(kode: 'KONEKSI_TIDAK_VALID' | 'IDENTITAS_TIDAK_VALID' | 'TANTANGAN_TIDAK_VALID' | 'TANTANGAN_KEDALUWARSA' | 'BUKTI_TIDAK_VALID' | 'GAGAL', pesan: string): HasilAutentikasiPeerIPCNativeV1 {
  return { berhasil: false, kode, pesan };
}

export function buatAutentikatorPeerIPCNativeV1(penyedia: PenyediaKeamananPeerIPCNativeV1) {
  const tantangan = new Map<string, TantanganTersimpan>();
  const sesi = new Map<string, SesiPeerIPCNativeV1>();
  const generasiKoneksi = new Map<string, number>();
  let pembuatanTantanganAktif = 0;
  const sekarang = penyedia.sekarang ?? (() => Date.now());
  const ttlTantangan = Math.min(60_000, Math.max(1_000, penyedia.masaBerlakuTantanganMs ?? 15_000));
  const ttlSesi = Math.min(8 * 60 * 60_000, Math.max(60_000, penyedia.masaBerlakuSesiMs ?? 30 * 60_000));
  const maksimum = Math.min(4096, Math.max(1, penyedia.jumlahTantanganMaksimum ?? 256));

  function bersihkan(): void {
    const waktu = sekarang();
    for (const [id, t] of tantangan) if (t.berlakuSampai <= waktu) tantangan.delete(id);
    for (const [id, s] of sesi) if (s.berlakuSampai <= waktu) sesi.delete(id);
  }

  async function identitas(idKoneksi: string): Promise<IdentitasPeerTerautentikasiIPCNativeV1 | null> {
    if (!REGEX_ID.test(idKoneksi)) return null;
    try {
      const nilai = await penyedia.bacaIdentitasPeerTerautentikasi(idKoneksi);
      return identitasValid(nilai) ? Object.freeze({
        idPeer: nilai.idPeer,
        subjek: nilai.subjek,
        sidikKredensial: nilai.sidikKredensial,
      }) : null;
    } catch {
      // Kegagalan provider identitas harus menolak autentikasi, bukan bocor sebagai exception.
      return null;
    }
  }

  return Object.freeze({
    async buatTantangan(idKoneksi: string): Promise<HasilTantanganPeerIPCNativeV1 | HasilAutentikasiPeerIPCNativeV1> {
      bersihkan();
      if (!REGEX_ID.test(idKoneksi)) return gagal('KONEKSI_TIDAK_VALID', 'ID koneksi host tidak valid.');
      // Reservasi dilakukan sebelum await agar panggilan paralel tidak melewati batas kapasitas.
      if (tantangan.size + pembuatanTantanganAktif >= maksimum) {
        return gagal('GAGAL', 'Kapasitas tantangan sementara penuh.');
      }
      pembuatanTantanganAktif += 1;
      const generasi = generasiKoneksi.get(idKoneksi) ?? 0;
      const koneksiMasihAktif = () => (generasiKoneksi.get(idKoneksi) ?? 0) === generasi;
      try {
        const peer = await identitas(idKoneksi);
        if (!koneksiMasihAktif()) return gagal('KONEKSI_TIDAK_VALID', 'Koneksi telah diputus saat pembuatan tantangan.');
        if (!peer) return gagal('IDENTITAS_TIDAK_VALID', 'Kredensial peer tidak dapat diverifikasi oleh host.');
        let idTantangan: string;
        let nonce: string;
        try {
          [idTantangan, nonce] = await Promise.all([
            penyedia.buatNilaiAcak(24),
            penyedia.buatNilaiAcak(32),
          ]);
        } catch {
          return gagal('GAGAL', 'Penyedia CSPRNG gagal membuat tantangan.');
        }
        if (!koneksiMasihAktif()) return gagal('KONEKSI_TIDAK_VALID', 'Koneksi telah diputus saat pembuatan tantangan.');
        if (!REGEX_ACAK.test(idTantangan) || !REGEX_ACAK.test(nonce)) {
          return gagal('GAGAL', 'Penyedia CSPRNG menghasilkan nilai yang tidak valid.');
        }
        const berlakuSampai = sekarang() + ttlTantangan;
        if (tantangan.has(idTantangan) ||
            [...sesi.values()].some(x => x.idSesi === idTantangan)) {
          return gagal('GAGAL', 'Penyedia CSPRNG menghasilkan ID tantangan duplikat.');
        }
        tantangan.set(idTantangan, { idKoneksi, identitas: peer, nonce, berlakuSampai });
        return { berhasil: true, tantangan: { idTantangan, nonce, versiProtokol: 1, berlakuSampai } };
      } finally {
        pembuatanTantanganAktif -= 1;
      }
    },

    async autentikasi(input: { idKoneksi: string; idTantangan: string; bukti: string }): Promise<HasilAutentikasiPeerIPCNativeV1> {
      bersihkan();
      if (!input || !REGEX_ID.test(input.idKoneksi)) return gagal('KONEKSI_TIDAK_VALID', 'ID koneksi host tidak valid.');
      if (!REGEX_ACAK.test(input.idTantangan)) return gagal('TANTANGAN_TIDAK_VALID', 'ID tantangan tidak valid.');
      if (typeof input.bukti !== 'string' || input.bukti.length < 16 || input.bukti.length > 8192) {
        return gagal('BUKTI_TIDAK_VALID', 'Bukti autentikasi tidak valid.');
      }
      const tersimpan = tantangan.get(input.idTantangan);
      // Konsumsi tantangan sebelum operasi async: dua permintaan paralel tidak dapat memakai nonce yang sama.
      tantangan.delete(input.idTantangan);
      if (!tersimpan || tersimpan.idKoneksi !== input.idKoneksi) return gagal('TANTANGAN_TIDAK_VALID', 'Tantangan tidak dikenal atau bukan milik koneksi ini.');
      if (tersimpan.berlakuSampai <= sekarang()) return gagal('TANTANGAN_KEDALUWARSA', 'Tantangan telah kedaluwarsa.');
      const generasi = generasiKoneksi.get(input.idKoneksi) ?? 0;
      const koneksiMasihAktif = () => (generasiKoneksi.get(input.idKoneksi) ?? 0) === generasi;
      const peerSekarang = await identitas(input.idKoneksi);
      if (!koneksiMasihAktif()) return gagal('KONEKSI_TIDAK_VALID', 'Koneksi telah diputus selama autentikasi.');
      if (!peerSekarang || !samaIdentitas(tersimpan.identitas, peerSekarang)) {
        return gagal('IDENTITAS_TIDAK_VALID', 'Identitas peer berubah atau tidak lagi tepercaya.');
      }
      let valid = false;
      try {
        valid = await penyedia.verifikasiBukti({
          identitas: tersimpan.identitas,
          idKoneksi: input.idKoneksi,
          idTantangan: input.idTantangan,
          nonce: tersimpan.nonce,
          versiProtokol: 1,
          bukti: input.bukti,
        });
      } catch { valid = false; }
      if (!koneksiMasihAktif()) return gagal('KONEKSI_TIDAK_VALID', 'Koneksi telah diputus selama autentikasi.');
      if (!valid) return gagal('BUKTI_TIDAK_VALID', 'Bukti kriptografis peer ditolak.');
      let idSesi: string;
      try { idSesi = await penyedia.buatNilaiAcak(32); }
      catch { return gagal('GAGAL', 'Penyedia CSPRNG gagal membuat ID sesi.'); }
      if (!koneksiMasihAktif()) return gagal('KONEKSI_TIDAK_VALID', 'Koneksi telah diputus selama autentikasi.');
      if (!REGEX_ACAK.test(idSesi) ||
          [...sesi.values()].some(x => x.idSesi === idSesi) ||
          tantangan.has(idSesi)) {
        return gagal('GAGAL', 'Penyedia CSPRNG menghasilkan ID sesi tidak valid atau duplikat.');
      }
      const hasil: SesiPeerIPCNativeV1 = Object.freeze({
        idSesi,
        subjek: tersimpan.identitas.subjek,
        idPeer: tersimpan.identitas.idPeer,
        sidikKredensial: tersimpan.identitas.sidikKredensial,
        berlakuSampai: sekarang() + ttlSesi,
      });
      sesi.set(input.idKoneksi, hasil);
      return { berhasil: true, sesi: hasil };
    },

    async bacaSesiTepercaya(idKoneksi: string): Promise<SesiTepercayaIPCNativeV1 | null> {
      bersihkan();
      const aktif = sesi.get(idKoneksi);
      if (!aktif) return null;
      const peer = await identitas(idKoneksi);
      // Putuskan/penggantian sesi dapat terjadi saat provider identitas sedang await.
      if (sesi.get(idKoneksi) !== aktif) return null;
      if (!peer || peer.idPeer !== aktif.idPeer || peer.subjek !== aktif.subjek ||
          peer.sidikKredensial !== aktif.sidikKredensial) {
        sesi.delete(idKoneksi);
        return null;
      }
      return { idSesi: aktif.idSesi, subjek: aktif.subjek };
    },

    putuskan(idKoneksi: string): void {
      generasiKoneksi.set(idKoneksi, (generasiKoneksi.get(idKoneksi) ?? 0) + 1);
      sesi.delete(idKoneksi);
      for (const [id, t] of tantangan) if (t.idKoneksi === idKoneksi) tantangan.delete(id);
    },

    statistik(): { tantanganTertunda: number; sesiAktif: number } {
      bersihkan();
      return { tantanganTertunda: tantangan.size, sesiAktif: sesi.size };
    },
  });
}
