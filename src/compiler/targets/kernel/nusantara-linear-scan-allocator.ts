/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 *
 * Phase 610 — linear scan register allocator untuk interval hidup NIR.
 * Modul ini murni: tidak mengubah NIR, tidak menulis kode mesin, dan tidak
 * menganggap interval yang tumpang tindih dapat berbagi register.
 */

export interface RentangHidup {
  readonly nilai: string;
  readonly mulai: number;
  readonly akhir: number;
}

export interface HasilAlokasiRegister {
  readonly register: ReadonlyMap<string, number>;
  readonly spill: readonly RentangHidup[];
}

function validasiRentang(interval: RentangHidup): void {
  if (!interval.nilai || !Number.isSafeInteger(interval.mulai) ||
      !Number.isSafeInteger(interval.akhir) || interval.mulai < 0 ||
      interval.akhir < interval.mulai) {
    throw new RangeError('Rentang hidup tidak valid.');
  }
}

/**
 * Mengalokasikan nomor register abstrak [0, jumlahRegister).
 * Interval dengan akhir == mulai dianggap tidak tumpang tindih (closed endpoints
 * tidak digunakan; interval hidup adalah [mulai, akhir)).
 */
export function alokasikanRegisterLinearScan(
  rentang: readonly RentangHidup[],
  jumlahRegister: number,
): HasilAlokasiRegister {
  if (!Number.isSafeInteger(jumlahRegister) || jumlahRegister < 1 || jumlahRegister > 256) {
    throw new RangeError('Jumlah register harus bilangan bulat 1 sampai 256.');
  }
  const seen = new Set<string>();
  for (const item of rentang) {
    validasiRentang(item);
    if (seen.has(item.nilai)) throw new Error(`Nilai hidup duplikat: ${item.nilai}`);
    seen.add(item.nilai);
  }

  const terurut = [...rentang].sort((a, b) =>
    a.mulai - b.mulai || a.akhir - b.akhir || a.nilai.localeCompare(b.nilai));
  const aktif: Array<{ rentang: RentangHidup; register: number }> = [];
  const bebas = Array.from({ length: jumlahRegister }, (_, index) => index);
  const hasil = new Map<string, number>();
  const spill: RentangHidup[] = [];

  for (const sekarang of terurut) {
    // Interval berakhir tepat pada titik mulai sudah tidak hidup.
    for (let i = aktif.length - 1; i >= 0; i--) {
      if (aktif[i].rentang.akhir <= sekarang.mulai) {
        bebas.push(aktif[i].register);
        aktif.splice(i, 1);
      }
    }
    bebas.sort((a, b) => a - b);

    if (bebas.length > 0) {
      const register = bebas.shift()!;
      hasil.set(sekarang.nilai, register);
      aktif.push({ rentang: sekarang, register });
      aktif.sort((a, b) => a.rentang.akhir - b.rentang.akhir);
      continue;
    }

    const terakhir = aktif[aktif.length - 1];
    if (terakhir && terakhir.rentang.akhir > sekarang.akhir) {
      // Spill interval aktif yang paling jauh berakhir; register dialihkan ke
      // interval baru yang lebih pendek sehingga tekanan hidup berikutnya turun.
      hasil.delete(terakhir.rentang.nilai);
      spill.push(terakhir.rentang);
      hasil.set(sekarang.nilai, terakhir.register);
      aktif[aktif.length - 1] = { rentang: sekarang, register: terakhir.register };
      aktif.sort((a, b) => a.rentang.akhir - b.rentang.akhir);
    } else {
      spill.push(sekarang);
    }
  }

  return Object.freeze({
    register: hasil,
    spill: Object.freeze(spill.slice().sort((a, b) =>
      a.mulai - b.mulai || a.akhir - b.akhir || a.nilai.localeCompare(b.nilai))),
  });
}
