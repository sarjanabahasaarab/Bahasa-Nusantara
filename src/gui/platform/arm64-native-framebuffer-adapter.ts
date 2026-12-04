/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 231 — Kontrak adapter FFI untuk bridge kompositor native ARM64.
 *
 * Binding konkret harus disediakan host/platform. Modul TypeScript ini tidak
 * menganggap keberadaan FFI, pointer native, atau mapping framebuffer sendiri.
 */

export const BATAS_PERINTAH_BRIDGE_ARM64 = 4096;
export const VERSI_ABI_BRIDGE_ARM64 = 1;

export type PerintahGambarNativeARM64 =
  | {
      readonly kind: 'pixel';
      readonly x: number;
      readonly y: number;
      readonly red: number;
      readonly green: number;
      readonly blue: number;
      readonly alpha: number;
    }
  | {
      readonly kind: 'fill-rect';
      readonly x: number;
      readonly y: number;
      readonly width: number;
      readonly height: number;
      readonly red: number;
      readonly green: number;
      readonly blue: number;
      readonly alpha: number;
    };

export interface PerintahGambarABIARM64 {
  readonly kind: 1 | 2;
  readonly x: number;
  readonly y: number;
  readonly width: number;
  readonly height: number;
  readonly red: number;
  readonly green: number;
  readonly blue: number;
  readonly alpha: number;
}

export interface HasilBridgeNativeARM64 {
  readonly status: number;
  readonly commandsProcessed: number;
  readonly pixelsWritten: number;
  readonly surfaceStatus: number;
}

export interface BindingBridgeNativeARM64 {
  /** Versi ABI yang benar-benar diekspor pustaka native. */
  versiABI(): number;
  /** Menjalankan batch pada handle permukaan yang dipinjam dari pemilik mapping. */
  execute(surfaceHandle: number, commands: readonly PerintahGambarABIARM64[]): HasilBridgeNativeARM64;
}

export interface PemeriksaLeaseFramebufferARM64 {
  /** Harus false setelah pemilik mapping mulai melepas atau meng-unmap lease. */
  masihAktif(): boolean;
}

export type StatusAdapterFramebufferARM64 =
  | 'siap'
  | 'ditutup'
  | 'lease_tidak_aktif'
  | 'abi_tidak_cocok';

export class KesalahanAdapterFramebufferARM64 extends Error {
  constructor(
    public readonly kode: 'ABI_TIDAK_COCOK' | 'LEASE_TIDAK_AKTIF' | 'ADAPTER_DITUTUP' |
      'PERINTAH_TIDAK_VALID' | 'BATCH_TERLALU_BESAR' | 'EKSEKUSI_NATIVE_GAGAL',
    pesan: string
  ) {
    super(pesan);
    this.name = 'KesalahanAdapterFramebufferARM64';
  }
}

function bilanganBulatDalam(nilai: number, minimum: number, maksimum: number): boolean {
  return Number.isSafeInteger(nilai) && nilai >= minimum && nilai <= maksimum;
}

function validasiWarna(nilai: number): boolean {
  return bilanganBulatDalam(nilai, 0, 255);
}

function salinDanValidasiPerintah(
  perintah: readonly PerintahGambarNativeARM64[]
): readonly PerintahGambarABIARM64[] {
  if (!Array.isArray(perintah) || perintah.length > BATAS_PERINTAH_BRIDGE_ARM64) {
    throw new KesalahanAdapterFramebufferARM64('BATCH_TERLALU_BESAR', 'Batch perintah melebihi batas 4096.');
  }
  return Object.freeze(perintah.map((item) => {
    if (!item || !bilanganBulatDalam(item.x, -2147483648, 2147483647) ||
        !bilanganBulatDalam(item.y, -2147483648, 2147483647) ||
        !validasiWarna(item.red) || !validasiWarna(item.green) ||
        !validasiWarna(item.blue) || !validasiWarna(item.alpha)) {
      throw new KesalahanAdapterFramebufferARM64('PERINTAH_TIDAK_VALID', 'Koordinat atau kanal warna tidak valid.');
    }
    if (item.kind === 'pixel') {
      if (item.x < 0 || item.y < 0) {
        throw new KesalahanAdapterFramebufferARM64('PERINTAH_TIDAK_VALID', 'Koordinat piksel harus tidak negatif.');
      }
      return Object.freeze({
        kind: 1 as const, x: item.x, y: item.y, width: 0, height: 0,
        red: item.red, green: item.green, blue: item.blue, alpha: item.alpha,
      });
    }
    if (item.kind === 'fill-rect' &&
        bilanganBulatDalam(item.width, 1, 0xffffffff) &&
        bilanganBulatDalam(item.height, 1, 0xffffffff)) {
      return Object.freeze({
        kind: 2 as const, x: item.x, y: item.y, width: item.width, height: item.height,
        red: item.red, green: item.green, blue: item.blue, alpha: item.alpha,
      });
    }
    throw new KesalahanAdapterFramebufferARM64('PERINTAH_TIDAK_VALID', 'Jenis atau ukuran perintah gambar tidak valid.');
  }));
}

/**
 * Adapter meminjam surfaceHandle dan lease; adapter tidak pernah melepas lease.
 * Pemilik mapping wajib menunggu tutup() selesai sebelum melakukan unmap.
 */
export class AdapterFramebufferNativeARM64 {
  private statusSaatIni: StatusAdapterFramebufferARM64 = 'siap';
  private antrean: Promise<void> = Promise.resolve();

  constructor(
    private readonly binding: BindingBridgeNativeARM64,
    private readonly surfaceHandle: number,
    private readonly lease: PemeriksaLeaseFramebufferARM64
  ) {
    if (!Number.isSafeInteger(surfaceHandle) || surfaceHandle <= 0) {
      throw new RangeError('Handle permukaan native harus bilangan bulat positif.');
    }
    if (binding.versiABI() !== VERSI_ABI_BRIDGE_ARM64) {
      this.statusSaatIni = 'abi_tidak_cocok';
      throw new KesalahanAdapterFramebufferARM64('ABI_TIDAK_COCOK', 'Versi ABI bridge native tidak cocok.');
    }
    if (!lease.masihAktif()) {
      this.statusSaatIni = 'lease_tidak_aktif';
      throw new KesalahanAdapterFramebufferARM64('LEASE_TIDAK_AKTIF', 'Mapping framebuffer belum aktif.');
    }
  }

  public status(): StatusAdapterFramebufferARM64 {
    return this.statusSaatIni;
  }

  public async kirim(perintah: readonly PerintahGambarNativeARM64[]): Promise<HasilBridgeNativeARM64> {
    if (this.statusSaatIni !== 'siap') {
      throw new KesalahanAdapterFramebufferARM64('ADAPTER_DITUTUP', 'Adapter framebuffer tidak menerima perintah baru.');
    }
    const batch = salinDanValidasiPerintah(perintah);
    const eksekusi = this.antrean.then(() => {
      if (this.statusSaatIni !== 'siap') {
        throw new KesalahanAdapterFramebufferARM64('ADAPTER_DITUTUP', 'Adapter telah ditutup sebelum batch dijalankan.');
      }
      if (!this.lease.masihAktif()) {
        throw new KesalahanAdapterFramebufferARM64('LEASE_TIDAK_AKTIF', 'Lease framebuffer tidak lagi aktif.');
      }
      const hasil = this.binding.execute(this.surfaceHandle, batch);
      if (!hasil || hasil.status !== 0 ||
          !bilanganBulatDalam(hasil.commandsProcessed, 0, batch.length) ||
          !bilanganBulatDalam(hasil.pixelsWritten, 0, Number.MAX_SAFE_INTEGER)) {
        throw new KesalahanAdapterFramebufferARM64('EKSEKUSI_NATIVE_GAGAL', 'Bridge native mengembalikan hasil tidak valid atau gagal.');
      }
      return Object.freeze({ ...hasil });
    });
    this.antrean = eksekusi.then(() => undefined, () => undefined);
    return eksekusi;
  }

  /** Menolak batch baru dan menunggu seluruh batch yang sudah diterima selesai. */
  public async tutup(): Promise<void> {
    if (this.statusSaatIni === 'siap') this.statusSaatIni = 'ditutup';
    await this.antrean;
  }
}
