/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Phase 613 — ELF64 relocatable object writer x86-64.
 */
export interface OpsiObjekELF64 {
  readonly namaSimbol: string;
  readonly kode: Uint8Array;
}
const ALIGN = (n: number, a: number): number => Math.ceil(n / a) * a;
function tulisNama(target: Uint8Array, offset: number, value: string): void {
  target.set(new TextEncoder().encode(value), offset);
}
export class PenulisObjekELF64 {
  public tulis(opsi: OpsiObjekELF64): Uint8Array {
    if (!opsi.namaSimbol || !/^[A-Za-z_.$][A-Za-z0-9_.$]*$/u.test(opsi.namaSimbol)) {
      throw new Error('Nama simbol fungsi ELF tidak valid.');
    }
    if (!(opsi.kode instanceof Uint8Array) || opsi.kode.length === 0) {
      throw new Error('Bagian .text harus berisi byte kode.');
    }
    const text = opsi.kode.slice();
    const strtab = Uint8Array.from([0, ...new TextEncoder().encode(opsi.namaSimbol), 0]);
    const shstrtab = Uint8Array.from([0, ...new TextEncoder().encode('.text'), 0,
      ...new TextEncoder().encode('.shstrtab'), 0,
      ...new TextEncoder().encode('.symtab'), 0,
      ...new TextEncoder().encode('.strtab'), 0]);
    const nameText = 1;
    const nameShstr = 7;
    const nameSym = 17;
    const nameStr = 25;
    const headerSize = 64, sectionSize = 64;
    const textOffset = 0x40;
    const shstrOffset = ALIGN(textOffset + text.length, 1);
    const symOffset = ALIGN(shstrOffset + shstrtab.length, 8);
    const strOffset = symOffset + 48;
    const shoff = ALIGN(strOffset + strtab.length, 8);
    const total = shoff + sectionSize * 5;
    if (!Number.isSafeInteger(total)) throw new RangeError('Ukuran objek ELF melampaui batas aman.');
    const out = new Uint8Array(total);
    const view = new DataView(out.buffer);
    out.set([0x7f,0x45,0x4c,0x46,2,1,1,0,0,0,0,0,0,0,0,0]);
    view.setUint16(16, 1, true); view.setUint16(18, 0x3e, true); view.setUint32(20, 1, true);
    view.setBigUint64(24, 0n, true); view.setBigUint64(32, 0n, true); view.setBigUint64(40, BigInt(shoff), true);
    view.setUint32(48, 0, true); view.setUint16(52, headerSize, true); view.setUint16(54, 0, true);
    view.setUint16(56, 0, true); view.setUint16(58, sectionSize, true); view.setUint16(60, 5, true);
    view.setUint16(62, 2, true);
    out.set(text, textOffset); out.set(shstrtab, shstrOffset); out.set(strtab, strOffset);
    // Symbol table: null symbol + one global STT_FUNC symbol in section 1 (.text).
    view.setUint32(symOffset + 24, 1, true);
    out[symOffset + 28] = 0x12; // STB_GLOBAL | STT_FUNC
    out[symOffset + 29] = 0;
    view.setUint16(symOffset + 30, 1, true);
    view.setBigUint64(symOffset + 32, 0n, true);
    view.setBigUint64(symOffset + 40, BigInt(text.length), true);
    const sh = (index: number, name: number, type: number, flags: bigint, offset: number,
      size: number, link: number, info: number, align: number, entsize: number): void => {
      const o = shoff + index * sectionSize;
      view.setUint32(o, name, true); view.setUint32(o + 4, type, true);
      view.setBigUint64(o + 8, flags, true); view.setBigUint64(o + 16, 0n, true);
      view.setBigUint64(o + 24, BigInt(offset), true); view.setBigUint64(o + 32, BigInt(size), true);
      view.setUint32(o + 40, link, true); view.setUint32(o + 44, info, true);
      view.setBigUint64(o + 48, BigInt(align), true); view.setBigUint64(o + 56, BigInt(entsize), true);
    };
    sh(1,nameText,1,6n,textOffset,text.length,0,0,16,0);
    sh(2,nameShstr,3,0n,shstrOffset,shstrtab.length,0,0,1,0);
    sh(3,nameSym,2,0n,symOffset,48,4,1,8,24);
    sh(4,nameStr,3,0n,strOffset,strtab.length,0,0,1,0);
    return out;
  }
}
