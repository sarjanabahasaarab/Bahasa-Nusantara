/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * NUSANTARA Programming Language - Web Application Framework (Phase 30)
 * Router: Penjaluran HTTP dengan pencocokan statis, parameter dinamis, dan route grouping.
 */

import {
  MetodeHTTP,
  PenanganRute,
  MiddlewareWeb,
  KonfigurasiRute,
  HasilPencocokanRute,
} from './jenis';

interface PolaSegmen {
  jenis: 'statis' | 'param';
  nilai: string;
}

interface RuteInternal {
  metode: MetodeHTTP | 'SEMUA';
  polaAsli: string;
  segmen: PolaSegmen[];
  penangan: PenanganRute;
  middleware: MiddlewareWeb[];
}

export class RouterWeb {
  private ruteList: RuteInternal[] = [];
  private prefixSaatIni: string = '';
  private middlewareSaatIni: MiddlewareWeb[] = [];

  constructor(prefix: string = '') {
    this.prefixSaatIni = this.normalisasiJalur(prefix);
  }

  public normalisasiJalur(jalur: string): string {
    if (!jalur || jalur === '/') return '/';
    let j = jalur.replace(/\/+/g, '/');
    if (!j.startsWith('/')) j = '/' + j;
    if (j.length > 1 && j.endsWith('/')) j = j.slice(0, -1);
    return j;
  }

  private uraiPola(pola: string): PolaSegmen[] {
    const bersih = this.normalisasiJalur(pola);
    if (bersih === '/') {
      return [{ jenis: 'statis', nilai: '' }];
    }
    const bagian = bersih.split('/').slice(1);
    return bagian.map(b => {
      if (b.startsWith(':')) {
        return { jenis: 'param', nilai: b.slice(1) };
      }
      return { jenis: 'statis', nilai: b };
    });
  }

  public daftarkan(
    metode: MetodeHTTP | 'SEMUA',
    pola: string,
    penangan: PenanganRute,
    middleware: MiddlewareWeb[] = []
  ): this {
    const jalurLengkap = this.normalisasiJalur(
      (this.prefixSaatIni === '/' ? '' : this.prefixSaatIni) + '/' + pola
    );
    const segmen = this.uraiPola(jalurLengkap);
    this.ruteList.push({
      metode,
      polaAsli: jalurLengkap,
      segmen,
      penangan,
      middleware: [...this.middlewareSaatIni, ...middleware],
    });
    return this;
  }

  public get(pola: string, penangan: PenanganRute, ...middleware: MiddlewareWeb[]): this {
    return this.daftarkan('GET', pola, penangan, middleware);
  }

  public post(pola: string, penangan: PenanganRute, ...middleware: MiddlewareWeb[]): this {
    return this.daftarkan('POST', pola, penangan, middleware);
  }

  public put(pola: string, penangan: PenanganRute, ...middleware: MiddlewareWeb[]): this {
    return this.daftarkan('PUT', pola, penangan, middleware);
  }

  public patch(pola: string, penangan: PenanganRute, ...middleware: MiddlewareWeb[]): this {
    return this.daftarkan('PATCH', pola, penangan, middleware);
  }

  public delete(pola: string, penangan: PenanganRute, ...middleware: MiddlewareWeb[]): this {
    return this.daftarkan('DELETE', pola, penangan, middleware);
  }

  public semua(pola: string, penangan: PenanganRute, ...middleware: MiddlewareWeb[]): this {
    return this.daftarkan('SEMUA', pola, penangan, middleware);
  }

  public grup(prefix: string, callback: (routerGrup: RouterWeb) => void): this {
    const routerAnak = new RouterWeb(
      (this.prefixSaatIni === '/' ? '' : this.prefixSaatIni) + '/' + prefix
    );
    routerAnak.middlewareSaatIni = [...this.middlewareSaatIni];
    callback(routerAnak);
    // Gabungkan rute anak ke router induk
    for (const r of routerAnak.dapatkanSeluruhRute()) {
      this.ruteList.push(r);
    }
    return this;
  }

  public dapatkanSeluruhRute(): RuteInternal[] {
    return [...this.ruteList];
  }

  public cocokkan(
    metode: MetodeHTTP,
    jalurReq: string
  ): {
    hasil: HasilPencocokanRute | null;
    metodeDiizinkan: MetodeHTTP[];
  } {
    const jalurBersih = this.normalisasiJalur(jalurReq);
    const bagianReq = jalurBersih === '/' ? [''] : jalurBersih.split('/').slice(1);
    const kandidatCocok: Array<{
      rute: RuteInternal;
      parameter: Record<string, string>;
      spesifisitas: number;
    }> = [];

    for (const r of this.ruteList) {
      if (r.segmen.length !== bagianReq.length) {
        continue;
      }

      let cocok = true;
      const params: Record<string, string> = {};
      let spesifisitas = 0;

      for (let i = 0; i < r.segmen.length; i++) {
        const seg = r.segmen[i];
        const valReq = bagianReq[i];

        if (seg.jenis === 'statis') {
          if (seg.nilai !== valReq) {
            cocok = false;
            break;
          }
          spesifisitas++;
        } else if (seg.jenis === 'param') {
          try {
            params[seg.nilai] = decodeURIComponent(valReq);
          } catch {
            params[seg.nilai] = valReq;
          }
        }
      }

      if (cocok) {
        kandidatCocok.push({ rute: r, parameter: params, spesifisitas });
      }
    }

    // Rute statis harus mengungguli rute parameter dinamis, terlepas dari
    // urutan pendaftaran. Untuk pola dengan tingkat spesifisitas sama,
    // urutan pendaftaran tetap menjadi aturan pemutus seri.
    const spesifisitasTerbaik = kandidatCocok.reduce(
      (terbaik, kandidat) => Math.max(terbaik, kandidat.spesifisitas),
      -1
    );
    const kandidatPrioritas = kandidatCocok.filter(
      kandidat => kandidat.spesifisitas === spesifisitasTerbaik
    );

    const metodeDiizinkan: Set<MetodeHTTP> = new Set();
    let ruteMetodeKhusus: RuteInternal | null = null;
    let parameterMetodeKhusus: Record<string, string> = {};
    let ruteSemuaMetode: RuteInternal | null = null;
    let parameterSemuaMetode: Record<string, string> = {};

    for (const kandidat of kandidatPrioritas) {
      const r = kandidat.rute;
      if (r.metode === 'SEMUA') {
        metodeDiizinkan.add(metode);
        if (!ruteSemuaMetode) {
          ruteSemuaMetode = r;
          parameterSemuaMetode = kandidat.parameter;
        }
      } else {
        metodeDiizinkan.add(r.metode);
        if (r.metode === metode && !ruteMetodeKhusus) {
          ruteMetodeKhusus = r;
          parameterMetodeKhusus = kandidat.parameter;
        }
      }
    }

    // Rute dengan metode HTTP eksplisit selalu mengungguli rute SEMUA,
    // meskipun rute SEMUA didaftarkan lebih dahulu.
    const ruteCocok = ruteMetodeKhusus ?? ruteSemuaMetode;
    const paramDitemukan = ruteMetodeKhusus
      ? parameterMetodeKhusus
      : parameterSemuaMetode;

    if (ruteCocok) {
      return {
        hasil: {
          rute: {
            metode: ruteCocok.metode,
            pola: ruteCocok.polaAsli,
            penangan: ruteCocok.penangan,
            middleware: ruteCocok.middleware,
          },
          parameter: paramDitemukan,
        },
        metodeDiizinkan: Array.from(metodeDiizinkan),
      };
    }

    return {
      hasil: null,
      metodeDiizinkan: Array.from(metodeDiizinkan),
    };
  }
}
