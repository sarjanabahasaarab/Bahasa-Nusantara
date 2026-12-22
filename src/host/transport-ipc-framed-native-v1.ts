/**
 * Fase 517 — transport IPC native berbasis frame.
 *
 * Lapisan ini netral platform: host menyediakan aliran byte tepercaya
 * (mis. kanal lokal native) dan mengikat identitas peer ke dispatcher.
 * Modul ini tidak membuka socket, tidak memakai Node/Linux/DBus, dan tidak
 * menganggap data dari renderer sebagai identitas atau otorisasi.
 */
import { BATAS_IPC_SISTEM_V1 } from './kontrak-ipc-layanan-sistem-native-v1';
import type { buatDispatcherIPCNativeV1 } from './dispatcher-ipc-layanan-sistem-native-v1';

export interface KanalByteIPCNativeV1 {
  readonly masuk: AsyncIterable<Uint8Array>;
  kirim(data: Uint8Array): Promise<void>;
  tutup(): Promise<void> | void;
}

export interface OpsiTransportIPCNativeV1 {
  readonly ukuranMaksimumFrame?: number;
}

export interface StatistikTransportIPCNativeV1 {
  readonly frameDiterima: number;
  readonly frameDikirim: number;
  readonly byteDiterima: number;
  readonly byteDikirim: number;
}

export class GalatTransportIPCNativeV1 extends Error {
  constructor(readonly kode: 'FRAME_TERLALU_BESAR' | 'FRAME_KOSONG' | 'FRAME_TIDAK_LENGKAP' | 'UTF8_TIDAK_VALID' | 'JSON_TIDAK_VALID' | 'KANAL_TIDAK_VALID') {
    super(kode);
    this.name = 'GalatTransportIPCNativeV1';
  }
}

type DispatcherNative = ReturnType<typeof buatDispatcherIPCNativeV1>;

function batasUkuran(nilai?: number): number {
  const batas = nilai ?? BATAS_IPC_SISTEM_V1.ukuranMaksimumByte;
  if (!Number.isInteger(batas) || batas < 1 || batas > BATAS_IPC_SISTEM_V1.ukuranMaksimumByte) {
    throw new RangeError('Ukuran maksimum frame harus berada pada rentang 1–65536 byte.');
  }
  return batas;
}

/** Format frame: panjang payload unsigned 32-bit big-endian, lalu payload UTF-8 JSON. */
export function enkodeFrameIPCNativeV1(nilai: unknown, ukuranMaksimum?: number): Uint8Array {
  const batas = batasUkuran(ukuranMaksimum);
  let payload: Uint8Array;
  try {
    const json = JSON.stringify(nilai);
    if (typeof json !== 'string') throw new Error('JSON tidak dapat diserialisasi.');
    payload = new TextEncoder().encode(json);
  } catch {
    throw new GalatTransportIPCNativeV1('JSON_TIDAK_VALID');
  }
  if (payload.byteLength === 0) throw new GalatTransportIPCNativeV1('FRAME_KOSONG');
  if (payload.byteLength > batas) throw new GalatTransportIPCNativeV1('FRAME_TERLALU_BESAR');
  const frame = new Uint8Array(payload.byteLength + 4);
  new DataView(frame.buffer).setUint32(0, payload.byteLength, false);
  frame.set(payload, 4);
  return frame;
}

/** Memecah stream byte menjadi payload JSON lengkap tanpa mengasumsikan batas chunk. */
export async function* bacaFrameIPCNativeV1(
  masuk: AsyncIterable<Uint8Array>,
  ukuranMaksimum?: number,
): AsyncGenerator<unknown> {
  const batas = batasUkuran(ukuranMaksimum);
  let header = new Uint8Array(4);
  let headerTerisi = 0;
  let payload: Uint8Array | null = null;
  let payloadTerisi = 0;

  for await (const potongan of masuk) {
    if (!(potongan instanceof Uint8Array)) throw new GalatTransportIPCNativeV1('KANAL_TIDAK_VALID');
    let offset = 0;
    while (offset < potongan.byteLength) {
      if (payload === null) {
        const ambil = Math.min(4 - headerTerisi, potongan.byteLength - offset);
        header.set(potongan.subarray(offset, offset + ambil), headerTerisi);
        headerTerisi += ambil;
        offset += ambil;
        if (headerTerisi < 4) continue;
        const panjang = new DataView(header.buffer).getUint32(0, false);
        if (panjang === 0) throw new GalatTransportIPCNativeV1('FRAME_KOSONG');
        if (panjang > batas) throw new GalatTransportIPCNativeV1('FRAME_TERLALU_BESAR');
        payload = new Uint8Array(panjang);
        payloadTerisi = 0;
      }
      const ambil = Math.min(payload.byteLength - payloadTerisi, potongan.byteLength - offset);
      payload.set(potongan.subarray(offset, offset + ambil), payloadTerisi);
      payloadTerisi += ambil;
      offset += ambil;
      if (payloadTerisi === payload.byteLength) {
        let teks: string;
        try { teks = new TextDecoder('utf-8', { fatal: true }).decode(payload); }
        catch { throw new GalatTransportIPCNativeV1('UTF8_TIDAK_VALID'); }
        let nilai: unknown;
        try { nilai = JSON.parse(teks); }
        catch { throw new GalatTransportIPCNativeV1('JSON_TIDAK_VALID'); }
        yield nilai;
        header = new Uint8Array(4);
        headerTerisi = 0;
        payload = null;
        payloadTerisi = 0;
      }
    }
  }
  if (headerTerisi !== 0 || payload !== null) {
    throw new GalatTransportIPCNativeV1('FRAME_TIDAK_LENGKAP');
  }
}

/**
 * Melayani satu koneksi secara berurutan (backpressure alami).
 * Satu dispatcher harus dibuat per peer/koneksi oleh host setelah autentikasi
 * peer berhasil; implementasi kanal bertanggung jawab atas kredensial peer.
 */
export async function layaniKoneksiIPCNativeV1(
  kanal: KanalByteIPCNativeV1,
  dispatcher: DispatcherNative,
  opsi: OpsiTransportIPCNativeV1 = {},
): Promise<StatistikTransportIPCNativeV1> {
  const batas = batasUkuran(opsi.ukuranMaksimumFrame);
  if (!kanal || !kanal.masuk || typeof kanal.kirim !== 'function' || typeof kanal.tutup !== 'function') {
    throw new GalatTransportIPCNativeV1('KANAL_TIDAK_VALID');
  }
  let frameDiterima = 0;
  let frameDikirim = 0;
  let byteDiterima = 0;
  let byteDikirim = 0;

  async function* aliranTerhitung(): AsyncGenerator<Uint8Array> {
    for await (const potongan of kanal.masuk) {
      if (!(potongan instanceof Uint8Array)) throw new GalatTransportIPCNativeV1('KANAL_TIDAK_VALID');
      byteDiterima += potongan.byteLength;
      yield potongan;
    }
  }

  try {
    for await (const pesan of bacaFrameIPCNativeV1(aliranTerhitung(), batas)) {
      frameDiterima += 1;
      const respons = await dispatcher.tangani(pesan);
      const frame = enkodeFrameIPCNativeV1(respons, batas);
      await kanal.kirim(frame);
      frameDikirim += 1;
      byteDikirim += frame.byteLength;
    }
    return { frameDiterima, frameDikirim, byteDiterima, byteDikirim };
  } finally {
    await kanal.tutup();
  }
}
