/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA OS - Multi-Level Priority Ready Queue
 * Target Milestone: Phase 48 (v0.48.0)
 */

import { Thread } from '../process/thread';
import { ThreadState } from '../process/types';

export class ReadyQueue {
  private readonly queues: Map<number, Thread[]> = new Map();
  private count: number = 0;

  constructor() {
    for (let p = 1; p <= 5; p++) {
      this.queues.set(p, []);
    }
  }

  public enqueue(thread: Thread): void {
    // Hanya thread baru atau READY yang boleh berada dalam antrean.
    // Jangan masukkan thread RUNNING/BLOCKED/WAITING/TERMINATED kembali
    // hanya karena pemanggil mengulang operasi enqueue.
    if (thread.state !== ThreadState.CREATED && thread.state !== ThreadState.READY) return;

    // Idempoten: hapus entri lama (termasuk bucket prioritas lama) sebelum
    // memasukkan kembali. Ini juga mencegah duplikasi akibat retry.
    this.remove(thread);
    thread.state = ThreadState.READY;
    const priority = Number.isInteger(thread.priority) && thread.priority >= 1 && thread.priority <= 5
      ? thread.priority
      : 3;
    const q = this.queues.get(priority)!;
    q.push(thread);
    this.count++;
  }

  /**
   * Hapus seluruh entri milik thread dari semua antrean prioritas.
   * Prioritas thread bisa berubah setelah enqueue; karena itu lokasi antrean
   * tidak boleh ditentukan hanya dari nilai priority saat remove dipanggil.
   */
  public remove(thread: Thread): boolean {
    let removed = false;
    for (const queue of this.queues.values()) {
      for (let index = queue.length - 1; index >= 0; index--) {
        if (queue[index] !== thread) continue;
        queue.splice(index, 1);
        this.count--;
        removed = true;
      }
    }
    return removed;
  }

  public dequeue(): Thread | null {
    while (this.count > 0) {
      // Prioritas 5 tertinggi turun ke 1 terendah.
      for (let p = 5; p >= 1; p--) {
        const q = this.queues.get(p)!;
        while (q.length > 0) {
          this.count--;
          const thread = q.shift()!;
          // Thread dapat dihentikan setelah masuk antrean. Jangan hidupkan kembali
          // TCB yang sudah tidak READY akibat terminasi atau transisi lifecycle lain.
          if (thread.state !== ThreadState.READY) continue;
          thread.state = ThreadState.RUNNING;
          return thread;
        }
      }
    }
    return null;
  }


  /** Jumlah thread runnable; entri stale yang sudah tidak READY tidak dihitung. */
  public getRunnableThreadCount(): number {
    let total = 0;
    for (const queue of this.queues.values()) {
      for (const thread of queue) {
        if (thread.state === ThreadState.READY) total++;
      }
    }
    return total;
  }

  /** Jumlah proses unik yang memiliki thread runnable di antrean atau sedang berjalan. */
  public getRunnableProcessCount(currentThread: Thread | null = null): number {
    const processIds = new Set<number>();
    if (currentThread?.state === ThreadState.RUNNING) {
      processIds.add(currentThread.pid);
    }
    for (const queue of this.queues.values()) {
      for (const thread of queue) {
        if (thread.state === ThreadState.READY) processIds.add(thread.pid);
      }
    }
    return processIds.size;
  }

  /** Jumlah thread READY yang benar-benar dapat dipilih scheduler. */
  public size(): number {
    return this.getRunnableThreadCount();
  }

  public isEmpty(): boolean {
    return this.getRunnableThreadCount() === 0;
  }

  /**
   * Kosongkan antrean dan kembalikan thread READY ke CREATED agar tidak
   * tertinggal dalam state runnable tanpa benar-benar terjadwal.
   * State thread non-READY tidak diubah.
   */
  public clear(): void {
    for (const q of this.queues.values()) {
      for (const thread of q) {
        if (thread.state === ThreadState.READY) {
          thread.state = ThreadState.CREATED;
        }
      }
      q.length = 0;
    }
    this.count = 0;
  }
}
