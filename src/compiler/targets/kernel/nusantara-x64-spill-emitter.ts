import { NusantaraX64Encoder, Register64, EncodedInstruction } from './nusantara-x64-encoder.js';
import { SlotStack } from './nusantara-x64-stack-frame.js';

export interface PermintaanSpill {
  readonly nilai: string;
  readonly register: Register64;
  readonly slot: number;
}
export interface HasilEmitterSpill {
  readonly simpan: readonly EncodedInstruction[];
  readonly pulihkan: readonly EncodedInstruction[];
}

/** Membuat instruksi spill/reload berdasarkan slot stack yang telah direncanakan. */
export function buatInstruksiSpill(
  permintaan: readonly PermintaanSpill[],
  slotStack: readonly SlotStack[],
): HasilEmitterSpill {
  const encoder = new NusantaraX64Encoder();
  const slotSpill = new Map(slotStack.filter(s => s.jenis === 'spill').map(s => [s.indeks, s]));
  const nilaiSeen = new Set<string>();
  const slotSeen = new Set<number>();
  const simpan: EncodedInstruction[] = [];
  const pulihkan: EncodedInstruction[] = [];
  for (const item of permintaan) {
    if (!item.nilai || nilaiSeen.has(item.nilai)) throw new Error('Nilai spill kosong atau duplikat.');
    nilaiSeen.add(item.nilai);
    if (slotSeen.has(item.slot)) throw new Error('Slot spill dipakai lebih dari sekali pada batch ini.');
    slotSeen.add(item.slot);
    const slot = slotSpill.get(item.slot);
    if (!slot || slot.ukuran < 8) throw new RangeError('Slot spill tidak tersedia atau lebih kecil dari 8 byte.');
    simpan.push(encoder.simpanKeStack(item.register, slot.offsetRbp));
    pulihkan.push(encoder.muatDariStack(item.register, slot.offsetRbp));
  }
  return Object.freeze({ simpan: Object.freeze(simpan), pulihkan: Object.freeze(pulihkan) });
}
