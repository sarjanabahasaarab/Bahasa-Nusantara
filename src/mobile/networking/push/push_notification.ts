/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Phase 39
 * Fondasi Integrasi Push Notification Mobile (FCM & APNs)
 */

import { NotifikasiPushMasuk } from '../types';
import { PenyimpananAmanMobile } from '../../security/secure_storage';
import type { AdaptorPlatformNative } from '../../native/adapters/platform_adapter';
import { HasilOperasiNative, buatHasilGagal, KodeGalatNative } from '../../native/core/result';

export class PengelolaNotifikasiPushMobile {
  private static instance: PengelolaNotifikasiPushMobile;
  private tokenPerangkat?: string;
  private readonly kunciPenyimpananToken = 'nusantara_mobile_push_device_token';
  private pendengarNotifikasi: Array<(notif: NotifikasiPushMasuk) => void> = [];
  private pendengarDeepLink: Array<(url: string) => void> = [];

  private constructor() {
    this.tokenPerangkat = PenyimpananAmanMobile.ambil(this.kunciPenyimpananToken) || undefined;
  }

  public static dapatkanInstance(): PengelolaNotifikasiPushMobile {
    if (!this.instance) {
      this.instance = new PengelolaNotifikasiPushMobile();
    }
    return this.instance;
  }

  /**
   * Mengembalikan token yang diterbitkan FCM/APNs oleh adapter native.
   * Token push tidak boleh dibuat sendiri: token acak lokal bukan token provider.
   */
  public dapatkanToken(): string {
    if (!this.tokenPerangkat) {
      throw new Error('Token push belum tersedia. Daftarkan perangkat melalui adapter native FCM/APNs terlebih dahulu.');
    }
    return this.tokenPerangkat;
  }

  /** Simpan token asli yang diterbitkan FCM/APNs. */
  public perbaruiToken(tokenBaru: string): void {
    if (typeof tokenBaru !== 'string' || !tokenBaru.trim() ||
      tokenBaru.length > 4096 || /[\\r\\n\\0]/.test(tokenBaru)) {
      throw new Error('Token push dari provider tidak valid.');
    }
    const token = tokenBaru.trim();
    if (!PenyimpananAmanMobile.simpan(this.kunciPenyimpananToken, token)) {
      throw new Error('Token push tidak dapat disimpan pada penyimpanan aman.');
    }
    this.tokenPerangkat = token;
  }

  /** Hapus token saat logout, pencabutan izin, atau unregister perangkat. */
  public hapusToken(): void {
    PenyimpananAmanMobile.hapus(this.kunciPenyimpananToken);
    this.tokenPerangkat = undefined;
  }

  public async daftarkanPerangkat(adaptor: AdaptorPlatformNative): Promise<HasilOperasiNative<{ token: string; provider: 'fcm' | 'apns' }>> {
    const hasil = await adaptor.daftarkanPush();
    if (!hasil.sukses || !hasil.data) return hasil;
    const providerDiharapkan = adaptor.namaPlatform === 'android' ? 'fcm' : adaptor.namaPlatform === 'ios' ? 'apns' : undefined;
    if (!providerDiharapkan || hasil.data.provider !== providerDiharapkan) return buatHasilGagal('Provider token push tidak sesuai dengan platform aktif.', KodeGalatNative.KESALAHAN_KONFIGURASI, 'kesalahan_konfigurasi', { platform: adaptor.namaPlatform, provider: hasil.data.provider });
    try { this.perbaruiToken(hasil.data.token); return hasil; }
    catch (err: any) { return buatHasilGagal(err?.message || 'Token push tidak dapat disimpan.', KodeGalatNative.ENKRIPSI_GAGAL, 'kesalahan_sistem'); }
  }

  public async hapusPendaftaranPerangkat(adaptor: AdaptorPlatformNative): Promise<HasilOperasiNative<void>> {
    const hasil = await adaptor.hapusPendaftaranPush();
    if (hasil.sukses) this.hapusToken();
    return hasil;
  }

  /**
   * Menangani kedatangan push notification dari sistem operasi
   */
  public terimaPush(payload: {
    id?: string;
    judul: string;
    pesan: string;
    data?: Record<string, any>;
    deepLink?: string;
    statusLatarBelakang?: boolean;
  }): NotifikasiPushMasuk {
    const notif: NotifikasiPushMasuk = {
      id: payload.id || `push_${Date.now()}`,
      judul: payload.judul,
      pesan: payload.pesan,
      data: payload.data,
      deepLink: payload.deepLink || payload.data?.deepLink,
      stempelWaktu: Date.now(),
      statusLatarBelakang: payload.statusLatarBelakang ?? false,
    };

    // Siarkan ke para pendengar
    for (const p of this.pendengarNotifikasi) {
      try {
        p(notif);
      } catch {}
    }

    // Jika ada deep link, kirimkan ke handler navigasi
    if (notif.deepLink) {
      for (const dl of this.pendengarDeepLink) {
        try {
          dl(notif.deepLink);
        } catch {}
      }
    }

    return notif;
  }

  public padaNotifikasi(callback: (notif: NotifikasiPushMasuk) => void): () => void {
    this.pendengarNotifikasi.push(callback);
    return () => {
      const idx = this.pendengarNotifikasi.indexOf(callback);
      if (idx !== -1) this.pendengarNotifikasi.splice(idx, 1);
    };
  }

  public padaDeepLink(callback: (url: string) => void): () => void {
    this.pendengarDeepLink.push(callback);
    return () => {
      const idx = this.pendengarDeepLink.indexOf(callback);
      if (idx !== -1) this.pendengarDeepLink.splice(idx, 1);
    };
  }
}
