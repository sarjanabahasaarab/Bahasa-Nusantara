/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Phase 227 - Synchronizes the desktop window manager with the framework compositor.
 */
import { PengelolaDesktop } from './desktop-shell';
import { KompositorDesktop, PermukaanDesktop, PeristiwaPointerDesktop, PeristiwaKeyboardDesktop, PersegiLayar } from './desktop-compositor';
import { JendelaGUI } from './window';

export interface OpsiPenghubungDesktop {
  gambarJendela: (jendela: JendelaGUI, damage: readonly PersegiLayar[]) => void | Promise<void>;
  pointerJendela?: (jendela: JendelaGUI, event: PeristiwaPointerDesktop & { lokalX: number; lokalY: number }) => void | Promise<void>;
  keyboardJendela?: (jendela: JendelaGUI, event: PeristiwaKeyboardDesktop) => void | Promise<void>;
  fokusJendela?: (jendela: JendelaGUI, aktif: boolean) => void | Promise<void>;
}
export interface HasilSinkronisasiDesktop { terdaftar: number; diperbarui: number; dihapus: number; fokus: string | null }

/** Adapter antara snapshot PengelolaDesktop dan permukaan KompositorDesktop. */
export class PenghubungDesktopKompositor {
  constructor(private readonly pengelola: PengelolaDesktop, private readonly kompositor: KompositorDesktop, private readonly opsi: OpsiPenghubungDesktop) {}

  public async sinkronkan(): Promise<HasilSinkronisasiDesktop> {
    const daftar = this.pengelola.daftar();
    const idsAktif = new Set(daftar.filter(s => s.status !== 'diminimalkan' && s.status !== 'tersembunyi').map(s => s.id));
    let terdaftar = 0, diperbarui = 0, dihapus = 0;
    const ada = new Map(this.kompositor.snapshot().permukaan.map(s => [s.id, s]));
    for (const snapshot of daftar) {
      const jendela = this.pengelola.dapatkan(snapshot.id);
      if (!jendela) continue;
      const batas = { x: snapshot.posisiX, y: snapshot.posisiY, lebar: snapshot.lebar, tinggi: snapshot.tinggi };
      const existing = ada.get(snapshot.id);
      if (!existing) {
        const surface: PermukaanDesktop = {
          id: snapshot.id, batas, terlihat: idsAktif.has(snapshot.id), selaluDiAtas: snapshot.selaluDiAtas,
          gambar: damage => this.opsi.gambarJendela(jendela, damage),
          pointer: this.opsi.pointerJendela ? event => this.opsi.pointerJendela!(jendela, event) : undefined,
          keyboard: this.opsi.keyboardJendela ? event => this.opsi.keyboardJendela!(jendela, event) : undefined,
          fokus: this.opsi.fokusJendela ? aktif => this.opsi.fokusJendela!(jendela, aktif) : undefined,
        };
        this.kompositor.daftarkan(surface);
        terdaftar++;
      } else {
        const berubah = existing.batas.x !== batas.x || existing.batas.y !== batas.y || existing.batas.lebar !== batas.lebar || existing.batas.tinggi !== batas.tinggi;
        if (berubah) this.kompositor.ubahBatas(snapshot.id, batas);
        existing.selaluDiAtas = snapshot.selaluDiAtas;
        existing.gambar = damage => this.opsi.gambarJendela(jendela, damage);
        existing.pointer = this.opsi.pointerJendela ? event => this.opsi.pointerJendela!(jendela, event) : undefined;
        existing.keyboard = this.opsi.keyboardJendela ? event => this.opsi.keyboardJendela!(jendela, event) : undefined;
        existing.fokus = this.opsi.fokusJendela ? aktif => this.opsi.fokusJendela!(jendela, aktif) : undefined;
        this.kompositor.tampilkan(snapshot.id, idsAktif.has(snapshot.id));
        diperbarui++;
      }
      if (snapshot.selaluDiAtas) this.kompositor.naikkan(snapshot.id);
    }
    for (const surface of [...this.kompositor.snapshot().permukaan]) {
      if (!daftar.some(s => s.id === surface.id) && this.kompositor.hapus(surface.id)) dihapus++;
    }
    const fokus = this.pengelola.dapatkanIdAktif();
    if (fokus && idsAktif.has(fokus) && this.kompositor.snapshot().idFokus !== fokus) await this.kompositor.setFokus(fokus);
    else if ((!fokus || !idsAktif.has(fokus)) && this.kompositor.snapshot().idFokus !== null) await this.kompositor.setFokus(null);
    return { terdaftar, diperbarui, dihapus, fokus: idsAktif.has(fokus ?? '') ? fokus : null };
  }
}