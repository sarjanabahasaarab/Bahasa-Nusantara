/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 225 — Pengelola Desktop dan Siklus Hidup Jendela.
 * Mengelola urutan-z, fokus, posisi, ukuran, dan status jendela tanpa
 * mengasumsikan backend compositor atau driver tertentu.
 */
import { KonfigurasiJendelaGUI, StatusJendela } from '../types';
import { JendelaGUI } from './window';

export interface BatasDesktop {
  lebar: number;
  tinggi: number;
}

export interface SnapshotJendelaDesktop {
  id: string;
  judul: string;
  posisiX: number;
  posisiY: number;
  lebar: number;
  tinggi: number;
  status: StatusJendela;
  selaluDiAtas: boolean;
  modal: boolean;
  urutanZ: number;
  aktif: boolean;
}

interface GeometriJendela {
  x: number;
  y: number;
  lebar: number;
  tinggi: number;
}

/**
 * Pengelola jendela tingkat desktop. Backend platform dapat membaca snapshot
 * untuk menggambar jendela, sementara event/fokus tetap dikelola secara terpusat.
 */
export class PengelolaDesktop {
  private readonly jendela = new Map<string, JendelaGUI>();
  private readonly urutan: string[] = [];
  private readonly geometriPulih = new Map<string, GeometriJendela>();
  private idAktif: string | null = null;

  public constructor(private readonly batas: BatasDesktop = { lebar: 1280, tinggi: 800 }) {
    if (!Number.isFinite(batas.lebar) || !Number.isFinite(batas.tinggi) || batas.lebar <= 0 || batas.tinggi <= 0) {
      throw new RangeError('Ukuran area desktop harus berupa angka positif.');
    }
  }

  public buka(konfigurasi: KonfigurasiJendelaGUI): JendelaGUI {
    if (!konfigurasi || typeof konfigurasi !== 'object') {
      throw new TypeError('Konfigurasi jendela wajib berupa objek.');
    }

    const lebarDiminta = konfigurasi.lebar ?? 800;
    const tinggiDiminta = konfigurasi.tinggi ?? 600;
    const lebarMin = konfigurasi.lebarMin ?? 1;
    const tinggiMin = konfigurasi.tinggiMin ?? 1;
    const lebarMaks = konfigurasi.lebarMaks ?? this.batas.lebar;
    const tinggiMaks = konfigurasi.tinggiMaks ?? this.batas.tinggi;
    const angkaPositif = (nilai: number): boolean => Number.isFinite(nilai) && nilai > 0;

    if (![lebarDiminta, tinggiDiminta, lebarMin, tinggiMin, lebarMaks, tinggiMaks].every(angkaPositif)) {
      throw new RangeError('Dimensi dan batas ukuran jendela harus berupa angka positif yang valid.');
    }
    if (lebarMin > lebarMaks || tinggiMin > tinggiMaks ||
        lebarMin > this.batas.lebar || tinggiMin > this.batas.tinggi) {
      throw new RangeError('Batas ukuran minimum jendela melampaui area desktop atau batas maksimum.');
    }
    if (konfigurasi.posisiX !== undefined && !Number.isFinite(konfigurasi.posisiX) ||
        konfigurasi.posisiY !== undefined && !Number.isFinite(konfigurasi.posisiY)) {
      throw new RangeError('Posisi jendela harus berupa angka finite.');
    }

    const lebar = Math.max(lebarMin, Math.min(lebarDiminta, lebarMaks, this.batas.lebar));
    const tinggi = Math.max(tinggiMin, Math.min(tinggiDiminta, tinggiMaks, this.batas.tinggi));
    const posisiAwalX = konfigurasi.tengahLayar
      ? (this.batas.lebar - lebar) / 2
      : konfigurasi.posisiX ?? 0;
    const posisiAwalY = konfigurasi.tengahLayar
      ? (this.batas.tinggi - tinggi) / 2
      : konfigurasi.posisiY ?? 0;
    // Sisakan setidaknya 48x32 piksel jendela agar title bar tetap dapat
    // dijangkau ketika konfigurasi aplikasi meminta posisi di luar layar.
    const posisiX = Math.round(Math.max(0, Math.min(this.batas.lebar - Math.min(48, lebar), posisiAwalX)));
    const posisiY = Math.round(Math.max(0, Math.min(this.batas.tinggi - Math.min(32, tinggi), posisiAwalY)));

    const j = new JendelaGUI({
      ...konfigurasi,
      lebar,
      tinggi,
      posisiX,
      posisiY,
      tengahLayar: false,
    });
    if (this.jendela.has(j.id)) throw new Error(`ID jendela sudah digunakan: ${j.id}`);

    const sebelumnya = this.idAktif ? this.jendela.get(this.idAktif) : undefined;
    this.jendela.set(j.id, j);
    this.urutan.push(j.id);
    // Perbarui status fokus secara sinkron agar dua pembukaan beruntun tidak
    // saling menimpa akibat event handler async yang belum selesai.
    this.idAktif = j.id;
    if (sebelumnya) void sebelumnya.picu('blur').catch(() => undefined);
    void j.picu('fokus').catch(() => undefined);
    return j;
  }

  public dapatkan(id: string): JendelaGUI | undefined {
    return this.jendela.get(id);
  }

  public dapatkanIdAktif(): string | null {
    return this.idAktif;
  }

  public daftar(): SnapshotJendelaDesktop[] {
    return this.urutan
      .map((id, urutanZ) => this.jendela.get(id))
      .filter((j): j is JendelaGUI => Boolean(j) && j!.status !== 'tersembunyi')
      .map((j) => ({
        id: j.id,
        judul: j.judul,
        posisiX: j.posisiX ?? 0,
        posisiY: j.posisiY ?? 0,
        lebar: j.lebar,
        tinggi: j.tinggi,
        status: j.status,
        selaluDiAtas: j.selaluDiAtas,
        modal: j.modal,
        urutanZ: this.urutan.indexOf(j.id),
        aktif: j.id === this.idAktif,
      }))
      .sort((a, b) => a.urutanZ - b.urutanZ);
  }

  public async fokus(id: string): Promise<boolean> {
    const j = this.jendela.get(id);
    if (!j || j.status === 'tersembunyi') return false;
    if (j.status === 'diminimalkan') j.pulihkan();
    const sebelumnya = this.idAktif ? this.jendela.get(this.idAktif) : undefined;
    this.urutan.splice(this.urutan.indexOf(id), 1);
    this.urutan.push(id);
    // Mutasi state dilakukan sebelum menunggu callback event sehingga fokus
    // selalu konsisten walau handler blur/fokus berjalan asynchronous.
    this.idAktif = id;
    const event: Promise<void>[] = [];
    if (sebelumnya && sebelumnya.id !== id) event.push(sebelumnya.picu('blur'));
    event.push(j.picu('fokus'));
    await Promise.all(event);
    return true;
  }

  public async minimalkan(id: string): Promise<boolean> {
    const j = this.jendela.get(id);
    if (!j || j.status === 'tersembunyi') return false;
    j.minimalkan();
    if (this.idAktif === id) {
      this.idAktif = null;
      const berikutnya = [...this.urutan].reverse().find(k => {
        const kandidat = this.jendela.get(k);
        return kandidat && kandidat.id !== id && kandidat.status !== 'tersembunyi' && kandidat.status !== 'diminimalkan';
      });
      if (berikutnya) await this.fokus(berikutnya);
    }
    return true;
  }

  public maksimalkan(id: string): boolean {
    const j = this.jendela.get(id);
    if (!j || j.status === 'tersembunyi' || j.status === 'diminimalkan') return false;
    if (j.status === 'dimaksimalkan') return this.pulihkan(id);
    this.geometriPulih.set(id, { x: j.posisiX ?? 0, y: j.posisiY ?? 0, lebar: j.lebar, tinggi: j.tinggi });
    j.setPosisi(0, 0).ubahUkuran(this.batas.lebar, this.batas.tinggi).maksimalkan();
    return true;
  }

  public pulihkan(id: string): boolean {
    const j = this.jendela.get(id);
    if (!j || j.status === 'tersembunyi') return false;
    const g = this.geometriPulih.get(id);
    if (g) {
      j.setPosisi(g.x, g.y).ubahUkuran(g.lebar, g.tinggi);
      this.geometriPulih.delete(id);
    }
    j.pulihkan();
    return true;
  }

  public pindahkan(id: string, x: number, y: number): boolean {
    const j = this.jendela.get(id);
    if (!j || j.status !== 'normal' || !Number.isFinite(x) || !Number.isFinite(y)) return false;
    j.setPosisi(Math.max(0, Math.min(this.batas.lebar - 48, Math.round(x))), Math.max(0, Math.min(this.batas.tinggi - 32, Math.round(y))));
    return true;
  }

  public ubahUkuran(id: string, lebar: number, tinggi: number): boolean {
    const j = this.jendela.get(id);
    if (!j || j.status !== 'normal' || !Number.isFinite(lebar) || !Number.isFinite(tinggi) || lebar <= 0 || tinggi <= 0) return false;
    j.ubahUkuran(Math.min(lebar, this.batas.lebar), Math.min(tinggi, this.batas.tinggi));
    return true;
  }

  public async tutup(id: string): Promise<boolean> {
    const j = this.jendela.get(id);
    if (!j || !(await j.tutup())) return false;
    this.jendela.delete(id);
    this.geometriPulih.delete(id);
    const idx = this.urutan.indexOf(id);
    if (idx >= 0) this.urutan.splice(idx, 1);
    if (this.idAktif === id) {
      this.idAktif = null;
      const berikutnya = [...this.urutan].reverse().find(k => {
        const kandidat = this.jendela.get(k);
        return kandidat && kandidat.status !== 'tersembunyi' && kandidat.status !== 'diminimalkan';
      });
      if (berikutnya) await this.fokus(berikutnya);
    }
    return true;
  }

  public async tutupSemua(): Promise<void> {
    for (const id of [...this.urutan].reverse()) await this.tutup(id);
  }
}
