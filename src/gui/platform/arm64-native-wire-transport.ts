/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 233 — transport FFI berbasis wire buffer untuk compositor ARM64.
 * Implementasi FFI disediakan host; modul ini tidak memanggil pointer C secara langsung.
 */
import { BATAS_PERINTAH_BRIDGE_ARM64, PemeriksaLeaseFramebufferARM64,
  HasilBridgeNativeARM64, KesalahanAdapterFramebufferARM64,
  VERSI_ABI_BRIDGE_ARM64 } from './arm64-native-framebuffer-adapter';
import { serialisasiPerintahBridgeARM64, UKURAN_RECORD_WIRE_ARM64,
  VERSI_WIRE_ABI_ARM64 } from './arm64-desktop-bridge-wire-abi';
import { PerintahGambarNativeARM64 } from './arm64-native-framebuffer-adapter';

export interface BindingWireNativeARM64 {
  versiABI(): number;
  /** Host harus menyalin atau mengonsumsi bytes secara sinkron sebelum return. */
  executeWire(surfaceHandle: number, bytes: Uint8Array, commandCount: number): HasilBridgeNativeARM64;
}

export type StatusTransportWireARM64 = 'siap' | 'menutup' | 'ditutup';

export class TransportWireNativeARM64 {
  private statusSaatIni: StatusTransportWireARM64 = 'siap';
  private menerima = true;
  private antrean: Promise<void> = Promise.resolve();

  constructor(
    private readonly binding: BindingWireNativeARM64,
    private readonly surfaceHandle: number,
    private readonly lease: PemeriksaLeaseFramebufferARM64
  ) {
    if (!Number.isSafeInteger(surfaceHandle) || surfaceHandle <= 0) {
      throw new RangeError('Handle permukaan native harus bilangan bulat positif.');
    }
    if (binding.versiABI() !== VERSI_ABI_BRIDGE_ARM64 ||
        VERSI_WIRE_ABI_ARM64 !== 1 || UKURAN_RECORD_WIRE_ARM64 !== 24) {
      throw new KesalahanAdapterFramebufferARM64('ABI_TIDAK_COCOK', 'Versi ABI native/wire tidak cocok.');
    }
    if (!lease.masihAktif()) {
      throw new KesalahanAdapterFramebufferARM64('LEASE_TIDAK_AKTIF', 'Lease framebuffer belum aktif.');
    }
  }

  public status(): StatusTransportWireARM64 { return this.statusSaatIni; }

  public kirim(commands: readonly PerintahGambarNativeARM64[]): Promise<HasilBridgeNativeARM64> {
    if (!this.menerima) {
      return Promise.reject(new KesalahanAdapterFramebufferARM64('ADAPTER_DITUTUP', 'Transport tidak menerima batch baru.'));
    }
    if (!Array.isArray(commands) || commands.length > BATAS_PERINTAH_BRIDGE_ARM64) {
      return Promise.reject(new KesalahanAdapterFramebufferARM64('BATCH_TERLALU_BESAR', 'Batch melebihi batas 4096.'));
    }
    let bytes: Uint8Array;
    try {
      bytes = serialisasiPerintahBridgeARM64(commands);
    } catch (error) {
      return Promise.reject(new KesalahanAdapterFramebufferARM64(
        'PERINTAH_TIDAK_VALID', error instanceof Error ? error.message : 'Perintah tidak valid.'));
    }
    // Snapshot privat: perubahan pada buffer sumber sesudah pemanggilan tidak memengaruhi batch.
    const snapshot = new Uint8Array(bytes);
    const run = this.antrean.then(() => {
      if (!this.lease.masihAktif()) {
        throw new KesalahanAdapterFramebufferARM64('LEASE_TIDAK_AKTIF', 'Lease framebuffer tidak lagi aktif.');
      }
      const result = this.binding.executeWire(this.surfaceHandle, snapshot, commands.length);
      if (!result || !Number.isSafeInteger(result.status) ||
          !Number.isSafeInteger(result.commandsProcessed) ||
          result.commandsProcessed < 0 || result.commandsProcessed > commands.length ||
          !Number.isSafeInteger(result.pixelsWritten) || result.pixelsWritten < 0 ||
          !Number.isSafeInteger(result.surfaceStatus)) {
        throw new KesalahanAdapterFramebufferARM64('EKSEKUSI_NATIVE_GAGAL', 'Hasil FFI tidak memenuhi kontrak.');
      }
      if (result.status !== 0) {
        throw new KesalahanAdapterFramebufferARM64('EKSEKUSI_NATIVE_GAGAL',
          `Native bridge gagal setelah ${result.commandsProcessed} perintah; status ${result.status}.`);
      }
      if (result.surfaceStatus !== 0) {
        throw new KesalahanAdapterFramebufferARM64('EKSEKUSI_NATIVE_GAGAL',
          `Surface framebuffer native melaporkan status ${result.surfaceStatus}.`);
      }
      if (result.commandsProcessed !== commands.length) {
        throw new KesalahanAdapterFramebufferARM64('EKSEKUSI_NATIVE_GAGAL', 'Native bridge tidak menyelesaikan seluruh batch.');
      }
      return Object.freeze({ ...result });
    });
    this.antrean = run.then(() => undefined, () => undefined);
    return run;
  }

  /** Pemilik mapping wajib menunggu ini sebelum melepas lease/unmap surface. */
  public async tutup(): Promise<void> {
    if (this.menerima) {
      this.menerima = false;
      this.statusSaatIni = 'menutup';
    }
    await this.antrean;
    this.statusSaatIni = 'ditutup';
  }
}
