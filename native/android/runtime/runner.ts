/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Browser-hosted official NUSANTARA interpreter entry for Android WebView.
 * The native host receives only bounded source and bounded textual output.
 */
import { Interpreter } from "../../../src/interpreter/interpreter";
import { OutputWriter } from "../../../src/interpreter/outputWriter";
import { PembacaBerkasMemori } from "../../../src/modul/pembacaBerkas";
import type { PerintahGambarNativeARM64 } from "../../../src/gui/platform/arm64-native-framebuffer-adapter";
import { FORMAT_PIKSEL_ANDROID_NATIVE, PenghubungKompositorAndroidNative } from "../../../src/gui/platform/android-native-compositor-bridge";
import type { HasilBatchKompositorAndroid } from "../../../src/gui/platform/android-native-compositor-bridge";

export interface HasilRuntimeAndroid {
  berhasil: boolean;
  keluaran: string[];
  galat?: string;
  durasiMs: number;
}

const BATAS_SUMBER = 256 * 1024;
const BATAS_BARIS_OUTPUT = 1000;
const BATAS_KARAKTER_OUTPUT = 256 * 1024;
const PENANDA_OUTPUT_DIPOTONG = "[Keluaran dibatasi oleh runtime Android]";

/**
 * Writer yang membatasi memori saat output dibuat, bukan setelah program selesai.
 * Ini mencegah program membanjiri heap WebView dengan ribuan baris keluaran.
 */
export class PenulisOutputAndroidTerbatas implements OutputWriter {
  private readonly baris: string[] = [];
  private totalKarakter = 0;
  private dipotong = false;

  public tulisBaris(teks: string): void {
    if (this.dipotong) return;

    const nilai = String(teks);
    const ruangPenanda = PENANDA_OUTPUT_DIPOTONG.length;
    const batasIsi = BATAS_KARAKTER_OUTPUT - ruangPenanda;

    // Sisakan satu slot baris dan ruang karakter untuk penanda truncation.
    if (this.baris.length >= BATAS_BARIS_OUTPUT - 1 ||
        this.totalKarakter >= batasIsi) {
      this.tambahkanPenanda();
      return;
    }

    const sisaIsi = batasIsi - this.totalKarakter;
    const aman = nilai.slice(0, sisaIsi);
    this.baris.push(aman);
    this.totalKarakter += aman.length;

    if (aman.length < nilai.length ||
        this.baris.length >= BATAS_BARIS_OUTPUT - 1 ||
        this.totalKarakter >= batasIsi) {
      this.tambahkanPenanda();
    }
  }

  private tambahkanPenanda(): void {
    if (this.dipotong) return;
    this.dipotong = true;
    if (this.baris.length < BATAS_BARIS_OUTPUT) {
      const ruangKarakter = BATAS_KARAKTER_OUTPUT - this.totalKarakter;
      if (ruangKarakter > 0) {
        const penanda = PENANDA_OUTPUT_DIPOTONG.slice(0, ruangKarakter);
        this.baris.push(penanda);
        this.totalKarakter += penanda.length;
      }
    }
  }

  public dapatkanSeluruhTeks(): string[] {
    return [...this.baris];
  }

  public bersihkan(): void {
    this.baris.length = 0;
    this.totalKarakter = 0;
    this.dipotong = false;
  }
}

export function jalankanKodeAndroid(sumber: string): HasilRuntimeAndroid {
  const mulai = Date.now();
  if (typeof sumber !== "string" || sumber.length === 0) {
    return { berhasil: false, keluaran: [], galat: "Kode sumber kosong.", durasiMs: 0 };
  }
  if (sumber.length > BATAS_SUMBER) {
    return { berhasil: false, keluaran: [], galat: "Ukuran kode melebihi batas 256 KiB.", durasiMs: 0 };
  }

  const buffer = new PenulisOutputAndroidTerbatas();
  try {
    const pembaca = new PembacaBerkasMemori({}, "/proyek");
    const interpreter = new Interpreter(buffer, {
      pembacaBerkas: pembaca,
      direktoriBasis: "/proyek",
      maksimalIterasiPerulangan: 10000,
      batasWaktuEksekusiMs: 3000,
      envOverrides: {},
      argumenCLI: [],
    });
    interpreter.jalankanKode(sumber, "/proyek");

    return {
      berhasil: true,
      keluaran: buffer.dapatkanSeluruhTeks(),
      durasiMs: Date.now() - mulai,
    };
  } catch (error) {
    const pesan = error instanceof Error ? error.message : String(error);
    return { berhasil: false, keluaran: [], galat: pesan.slice(0, 4000), durasiMs: Date.now() - mulai };
  }
}

declare global {
  interface Window {
    NusantaraNASBridge?: {
      platform(): string;
      bacaKatalog(): string;
      bacaAplikasiTerpasang(): string;
      periksaKesehatan(): string;
      bacaRiwayatVersi(idAplikasi: string): string;
    };
    nusantaraOS?: { nas?: unknown };
  }
}

declare global {
  interface Window {
    NusantaraMobileRuntime?: {
      siap: boolean;
      versi: string;
      jalankan: (sumber: string) => HasilRuntimeAndroid;
      kompositorNativeTersedia: () => boolean;
      gambarNative: (commands: readonly PerintahGambarNativeARM64[], width: number, height: number, strideBytes: number, pixelFormat?: number) => HasilBatchKompositorAndroid;
    };
  }
}

if (typeof window !== "undefined") {
  const kompositorNative = new PenghubungKompositorAndroidNative();
  window.NusantaraMobileRuntime = {
    siap: true,
    versi: "0.50.0",
    jalankan: jalankanKodeAndroid,
    kompositorNativeTersedia: () => kompositorNative.tersedia(),
    gambarNative: (commands, width, height, strideBytes, pixelFormat = FORMAT_PIKSEL_ANDROID_NATIVE.A8R8G8B8) =>
      kompositorNative.jalankan(commands, width, height, strideBytes, pixelFormat),
  };

  const nativeNAS = window.NusantaraNASBridge;
  if (nativeNAS) {
    window.nusantaraOS = {
      nas: {
        versiKontrak: 1 as const,
        platform: nativeNAS.platform() as "mobile-arm64" | "mobile-x86_64" | "pengembangan",
        bacaKatalog: async () => JSON.parse(nativeNAS.bacaKatalog()),
        bacaAplikasiTerpasang: async () => JSON.parse(nativeNAS.bacaAplikasiTerpasang()),
        periksaKesehatan: async () => JSON.parse(nativeNAS.periksaKesehatan()),
        bacaRiwayatVersi: async (idAplikasi: string) => JSON.parse(nativeNAS.bacaRiwayatVersi(idAplikasi)),
      },
    };
  }
}
