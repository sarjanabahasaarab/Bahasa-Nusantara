/**
 * @license
 * SPDX-License-Identifier: Apache-2.0
 * Fase 443 — kontrak saluran pencabutan sesi lintas instance.
 */

/** Adapter Redis Pub/Sub atau bus pesan bersama dapat memenuhi kontrak ini. */
export interface SaluranPencabutanSesiWebSocket {
  terbitkan(idSesi: string): Promise<void>;
  berlangganan(penangan: (idSesi: string) => void | Promise<void>): () => void;
}

/** Validasi fail-closed untuk profil hasil autentikasi tiket. */
export async function verifikasiSesiWebSocket(
  profil: { idPengguna?: string; metadata?: Record<string, unknown> } | null | undefined,
  pemeriksa: ((profil: any, tajuk: Record<string, string>) => Promise<boolean> | boolean) | undefined,
  tajuk: Record<string, string>
): Promise<boolean> {
  if (!profil?.idPengguna) return false;
  if (!pemeriksa) return true;
  const idSesi = profil.metadata?.idSesi;
  if (typeof idSesi !== 'string' || !idSesi.trim()) return false;
  try {
    return (await pemeriksa(profil, tajuk)) === true;
  } catch {
    return false;
  }
}
