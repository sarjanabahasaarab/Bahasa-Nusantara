/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Phase 237 — Penghubung batch gambar TypeScript ke Android WebView JNI.
 */
import { PerintahGambarNativeARM64 } from './arm64-native-framebuffer-adapter';
import { serialisasiPerintahBridgeARM64 } from './arm64-desktop-bridge-wire-abi';

export const FORMAT_PIKSEL_ANDROID_NATIVE = {
  A8R8G8B8: 1, X8R8G8B8: 2, A8B8G8R8: 3, X8B8G8R8: 4,
} as const;

export interface HasilBatchKompositorAndroid {
  readonly berhasil: boolean;
  readonly status?: number;
  readonly perintahDiproses?: number;
  readonly pikselDitulis?: number;
  readonly lebar?: number;
  readonly tinggi?: number;
  readonly galat?: string;
}
export interface AntarmukaKompositorAndroid {
  isAvailable(): boolean;
  executeWireBatch(wireBase64: string, width: number, height: number,
    strideBytes: number, pixelFormat: number): string;
}

function keBase64(bytes: Uint8Array): string {
  const alphabet = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/';
  let output = '';
  for (let i = 0; i < bytes.length; i += 3) {
    const a = bytes[i], hasB = i + 1 < bytes.length, hasC = i + 2 < bytes.length;
    const b = hasB ? bytes[i + 1] : 0, c = hasC ? bytes[i + 2] : 0;
    output += alphabet[a >> 2];
    output += alphabet[((a & 3) << 4) | (b >> 4)];
    output += hasB ? alphabet[((b & 15) << 2) | (c >> 6)] : '=';
    output += hasC ? alphabet[c & 63] : '=';
  }
  return output;
}

/** Meneruskan wire ABI v1 ke JavaScriptInterface Android yang dibatasi. */
export class PenghubungKompositorAndroidNative {
  private readonly host: AntarmukaKompositorAndroid | null;
  constructor(host?: AntarmukaKompositorAndroid | null) {
    this.host = host === undefined
      ? ((globalThis as unknown as { NusantaraNativeCompositor?: AntarmukaKompositorAndroid })
          .NusantaraNativeCompositor ?? null)
      : host;
  }

  public tersedia(): boolean {
    return !!this.host && this.host.isAvailable();
  }

  public jalankan(commands: readonly PerintahGambarNativeARM64[], width: number,
      height: number, strideBytes: number,
      pixelFormat: number = FORMAT_PIKSEL_ANDROID_NATIVE.A8R8G8B8): HasilBatchKompositorAndroid {
    if (!this.host) return { berhasil: false, galat: 'Bridge Android tidak tersedia.' };
    if (!this.host.isAvailable()) return { berhasil: false, galat: 'Library JNI tidak tersedia pada perangkat ini.' };
    if (![width, height, strideBytes, pixelFormat].every(Number.isSafeInteger) ||
        width <= 0 || height <= 0 || width > 4096 || height > 4096 ||
        strideBytes < width * 4 || strideBytes > width * 4 + 4096 ||
        strideBytes * height > 16 * 1024 * 1024 || pixelFormat < 1 || pixelFormat > 4) {
      throw new RangeError('Dimensi, stride, atau format native tidak valid.');
    }
    const wire = serialisasiPerintahBridgeARM64(commands);
    if (wire.byteLength > 4096 * 24) throw new RangeError('Batch wire melebihi 4096 perintah.');
    try {
      return JSON.parse(this.host.executeWireBatch(
        keBase64(wire), width, height, strideBytes, pixelFormat
      )) as HasilBatchKompositorAndroid;
    } catch (error) {
      return { berhasil: false, galat: error instanceof Error ? error.message : 'Respons bridge Android tidak valid.' };
    }
  }
}
