export interface PermintaanStackFrame {
  readonly ukuranLokal: number;
  readonly jumlahSlotSpill: number;
  readonly ukuranSlotSpill?: number;
  readonly alignment?: number;
}
export interface SlotStack {
  readonly indeks: number;
  readonly offsetRbp: number;
  readonly ukuran: number;
  readonly jenis: 'lokal' | 'spill';
}
export interface RencanaStackFrame {
  readonly ukuranLokal: number;
  readonly ukuranSpill: number;
  readonly ukuranFrame: number;
  readonly alignment: number;
  readonly slot: readonly SlotStack[];
  readonly rspAlignedAfterPrologue: true;
}
function validasiUkuran(n: number, nama: string): void {
  if (!Number.isSafeInteger(n) || n < 0) throw new RangeError(nama + ' harus bilangan bulat aman nonnegatif.');
}
export function rencanakanStackFrame(p: PermintaanStackFrame): RencanaStackFrame {
  const lokal=p.ukuranLokal, jumlah=p.jumlahSlotSpill;
  const ukuranSlot=p.ukuranSlotSpill ?? 8, alignment=p.alignment ?? 16;
  validasiUkuran(lokal,'Ukuran lokal'); validasiUkuran(jumlah,'Jumlah slot spill'); validasiUkuran(ukuranSlot,'Ukuran slot spill');
  if (ukuranSlot===0) throw new RangeError('Ukuran slot spill harus lebih dari nol.');
  if (!Number.isSafeInteger(alignment)||alignment<16||(alignment&(alignment-1))!==0) throw new RangeError('Alignment stack harus pangkat dua dan minimal 16 byte.');
  const ukuranSpill=jumlah*ukuranSlot;
  if (!Number.isSafeInteger(ukuranSpill)) throw new RangeError('Ukuran area spill melampaui batas aman.');
  const mentah=lokal+ukuranSpill;
  if (!Number.isSafeInteger(mentah)) throw new RangeError('Ukuran stack frame melampaui batas aman.');
  const ukuranFrame=Math.ceil(mentah/alignment)*alignment;
  if (!Number.isSafeInteger(ukuranFrame)) throw new RangeError('Ukuran stack frame melampaui batas aman.');
  const slot:SlotStack[]=[]; let offset=0;
  if(lokal>0){offset+=lokal;slot.push(Object.freeze({indeks:0,offsetRbp:-offset,ukuran:lokal,jenis:'lokal'}));}
  for(let i=0;i<jumlah;i++){offset+=ukuranSlot;slot.push(Object.freeze({indeks:i,offsetRbp:-offset,ukuran:ukuranSlot,jenis:'spill'}));}
  return Object.freeze({ukuranLokal:lokal,ukuranSpill,ukuranFrame,alignment,slot:Object.freeze(slot),rspAlignedAfterPrologue:true as const});
}
