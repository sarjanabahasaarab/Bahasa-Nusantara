/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Kebijakan tunggal jalur payload NAS untuk semua tahap paket.
 */
export function jalurRelatifAman(jalur: string): boolean {
  if (typeof jalur !== 'string' || !jalur || jalur.includes('\\') ||
      jalur.startsWith('/') || /^[A-Za-z]:/.test(jalur) ||
      /[\u0000-\u001f\u007f]/.test(jalur)) return false;
  return jalur.split('/').every(bagian => {
    if (!bagian || bagian === '.' || bagian === '..' ||
        /[<>:"|?*]/.test(bagian) || /[. ]$/.test(bagian)) return false;
    const dasar = bagian.split('.')[0].toUpperCase();
    return !/^(CON|PRN|AUX|NUL|COM[1-9]|LPT[1-9])$/.test(dasar);
  });
}
/** Kunci ekuivalensi lintas platform: Unicode NFC dan huruf kecil. */
export function kunciJalurPortabel(jalur: string): string {
  return jalur.split('/').map(bagian => bagian.normalize('NFC').toLowerCase()).join('/');
}
