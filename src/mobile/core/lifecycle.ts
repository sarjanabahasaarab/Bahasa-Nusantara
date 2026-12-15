/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Phase 37
 * Manajemen Siklus Hidup Aplikasi Mobile (Mobile Lifecycle Management)
 */

import { StatusLifecycleMobile } from '../types';

export type HookLifecycleMobile = (statusBaru: StatusLifecycleMobile, statusLama: StatusLifecycleMobile) => void | Promise<void>;

const TRANSISI_LIFECYCLE_DIIZINKAN: Record<StatusLifecycleMobile, readonly StatusLifecycleMobile[]> = {
  [StatusLifecycleMobile.DIBUAT]: [StatusLifecycleMobile.MEMULAI, StatusLifecycleMobile.BERHENTI],
  [StatusLifecycleMobile.MEMULAI]: [StatusLifecycleMobile.AKTIF, StatusLifecycleMobile.BERHENTI],
  [StatusLifecycleMobile.AKTIF]: [StatusLifecycleMobile.JEDA, StatusLifecycleMobile.LATAR_BELAKANG, StatusLifecycleMobile.BERHENTI],
  [StatusLifecycleMobile.JEDA]: [StatusLifecycleMobile.RESUME, StatusLifecycleMobile.LATAR_BELAKANG, StatusLifecycleMobile.BERHENTI],
  [StatusLifecycleMobile.RESUME]: [StatusLifecycleMobile.AKTIF, StatusLifecycleMobile.JEDA, StatusLifecycleMobile.LATAR_BELAKANG, StatusLifecycleMobile.BERHENTI],
  [StatusLifecycleMobile.LATAR_BELAKANG]: [StatusLifecycleMobile.RESUME, StatusLifecycleMobile.BERHENTI],
  [StatusLifecycleMobile.BERHENTI]: [StatusLifecycleMobile.DIHANCURKAN],
  [StatusLifecycleMobile.DIHANCURKAN]: [],
};

export class PengelolaLifecycleMobile {
  private status: StatusLifecycleMobile = StatusLifecycleMobile.DIBUAT;
  private paraPendengar: Set<HookLifecycleMobile> = new Set();
  private riwayatTransisi: Array<{ dari: StatusLifecycleMobile; ke: StatusLifecycleMobile; waktu: number }> = [];
  private antreanTransisi: Promise<void> = Promise.resolve();

  public getStatus(): StatusLifecycleMobile { return this.status; }
  public dapatkanStatus(): StatusLifecycleMobile { return this.status; }
  public apakahAktif(): boolean { return this.status === StatusLifecycleMobile.AKTIF; }
  public getRiwayat(): Array<{ dari: StatusLifecycleMobile; ke: StatusLifecycleMobile; waktu: number }> { return [...this.riwayatTransisi]; }

  public pasangPendengar(fn: HookLifecycleMobile): () => void {
    this.paraPendengar.add(fn);
    return () => this.paraPendengar.delete(fn);
  }

  public padaPerubahan(fn: HookLifecycleMobile): () => void { return this.pasangPendengar(fn); }

  public transisiKe(statusBaru: StatusLifecycleMobile): Promise<void> {
    const tugas = this.antreanTransisi.then(async () => {
      if (!Object.values(StatusLifecycleMobile).includes(statusBaru)) {
        throw new Error(`Status lifecycle mobile tidak dikenal: '${String(statusBaru)}'.`);
      }
      if (this.status === statusBaru) return;
      const statusLama = this.status;
      const transisiDiizinkan = TRANSISI_LIFECYCLE_DIIZINKAN[statusLama] || [];
      if (!transisiDiizinkan.includes(statusBaru)) {
        throw new Error(`Transisi lifecycle mobile tidak diizinkan: ${statusLama} -> ${statusBaru}.`);
      }
      this.status = statusBaru;
      this.riwayatTransisi.push({ dari: statusLama, ke: statusBaru, waktu: Date.now() });
      for (const fn of [...this.paraPendengar]) {
        try { await fn(statusBaru, statusLama); }
        catch (err) { console.error(`[LifecycleMobile] Galat saat memproses transisi ${statusLama} -> ${statusBaru}:`, err); }
      }
    });
    this.antreanTransisi = tugas.catch(() => undefined);
    return tugas;
  }

  public bersihkan(): void {
    this.paraPendengar.clear();
    this.riwayatTransisi = [];
    this.status = StatusLifecycleMobile.DIHANCURKAN;
  }
}
