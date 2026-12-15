/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - Kernel Message Queue Engine
 * Target Milestone: Phase 50 (v0.50.0)
 */

import { ProcessID } from '../process/types';
import { IPCMessage, IPCPermissions } from './types';

export class KernelMessageQueue {
  private readonly messages: IPCMessage[] = [];
  private nextMessageId = 1;
  public static readonly MAX_MESSAGES = 1024;
  public static readonly MAX_MESSAGE_SIZE_BYTES = 64 * 1024; // 64 KB

  constructor(
    public readonly id: string,
    public readonly ownerPid: ProcessID,
    public readonly permissions: IPCPermissions = IPCPermissions.READ_WRITE
  ) {}

  public send(
    senderPid: ProcessID,
    targetPid: ProcessID,
    type: string,
    payload: Uint8Array | string
  ): { success: boolean; error?: string } {
    if ((this.permissions & IPCPermissions.WRITE) === 0) {
      return { success: false, error: 'EACCES: Antrean IPC tidak mengizinkan penulisan' };
    }

    if (!Number.isInteger(senderPid) || senderPid < 0 ||
        !Number.isInteger(targetPid) || targetPid < 0) {
      return { success: false, error: 'EINVAL: Identitas proses IPC tidak valid' };
    }

    if (typeof type !== 'string' || type.trim().length === 0) {
      return { success: false, error: 'EINVAL: Jenis pesan IPC wajib diisi' };
    }

    if (this.messages.length >= KernelMessageQueue.MAX_MESSAGES) {
      return { success: false, error: 'Antrean pesan IPC penuh' };
    }

    const payloadLen = typeof payload === 'string'
      ? new TextEncoder().encode(payload).length
      : payload.length;

    if (payloadLen > KernelMessageQueue.MAX_MESSAGE_SIZE_BYTES) {
      return { success: false, error: 'Ukuran payload pesan IPC melebihi batas aman' };
    }

    // Salin payload biner agar pengirim tidak dapat mengubah pesan setelah dikirim.
    const ownedPayload = typeof payload === 'string' ? payload : new Uint8Array(payload);
    const msg: IPCMessage = {
      id: `${this.id}:msg:${this.nextMessageId++}`,
      senderPid,
      targetPid,
      timestamp: Date.now(),
      type: type.trim(),
      payload: ownedPayload,
    };

    this.messages.push(msg);
    return { success: true };
  }

  public receive(receiverPid: ProcessID): IPCMessage | null {
    if ((this.permissions & IPCPermissions.READ) === 0) return null;
    if (!Number.isInteger(receiverPid) || receiverPid < 0) return null;

    // Cari pesan pertama yang ditujukan untuk receiverPid atau broadcast (targetPid = 0).
    const idx = this.messages.findIndex(
      (m) => m.targetPid === receiverPid || m.targetPid === 0
    );
    if (idx === -1) return null;

    const [msg] = this.messages.splice(idx, 1);
    // Penerima memperoleh salinan payload agar tidak dapat memutasi buffer antrean.
    return {
      ...msg,
      payload: typeof msg.payload === 'string' ? msg.payload : new Uint8Array(msg.payload),
    };
  }

  public getMessageCount(): number {
    return this.messages.length;
  }

  public clear(): void {
    this.messages.length = 0;
  }
}
