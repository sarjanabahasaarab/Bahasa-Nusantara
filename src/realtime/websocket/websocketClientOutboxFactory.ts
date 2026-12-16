/**
 * @license SPDX-License-Identifier: Apache-2.0
 * Fase 485 — pemilih penyimpanan outbox lintas platform secara eksplisit.
 */
import type { PenyimpananPesanTertundaWebSocket } from './websocketClientOutbox';
import {
  PenyimpananOutboxNativeBridge,
  type JembatanOutboxNative,
  type PlatformOutboxNative,
} from './websocketClientOutboxNativeBridge';
import {
  PenyimpananOutboxIndexedDB,
  type OpsiPenyimpananOutboxIndexedDB,
} from './websocketClientOutboxIndexedDB';

export type PlatformPenyimpananOutbox = 'browser' | PlatformOutboxNative;

export interface OpsiPabrikOutbox {
  platform: PlatformPenyimpananOutbox;
  indexedDB?: OpsiPenyimpananOutboxIndexedDB['indexedDB'];
  jembatanNative?: JembatanOutboxNative;
}

/**
 * Platform harus ditentukan host. Factory tidak menebak platform dari user-agent,
 * sehingga salah deteksi tidak dapat mengarahkan data ke penyimpanan yang keliru.
 */
export function buatPenyimpananOutbox(
  opsi: OpsiPabrikOutbox,
): PenyimpananPesanTertundaWebSocket {
  if (!opsi || !['browser', 'android', 'desktop'].includes(opsi.platform)) {
    throw new TypeError('Platform penyimpanan outbox wajib ditentukan.');
  }
  if (opsi.platform === 'browser') {
    if (opsi.jembatanNative) throw new TypeError('Browser tidak menerima jembatan native.');
    return new PenyimpananOutboxIndexedDB({ indexedDB: opsi.indexedDB });
  }
  if (!opsi.jembatanNative) {
    throw new TypeError('Host Android/Desktop wajib menyediakan jembatan native.');
  }
  return new PenyimpananOutboxNativeBridge(
    opsi.platform as PlatformOutboxNative,
    opsi.jembatanNative,
  );
}
